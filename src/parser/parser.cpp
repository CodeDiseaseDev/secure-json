#include <sjson/parser.hpp>

#include "sjson/lexer.hpp"
#include "sjson/parser_result.hpp"
#include <sjson/json_document.hpp>
#include <sjson/json_member.hpp>

#include "sjson/arena.hpp"
#include "sjson/arena_vector.hpp"
#include "sjson/object_key_lookup_result.hpp"
#include "sjson/string_compare_result.hpp"
#include "sjson/string_decoder.hpp"

namespace sjson {
  parser::parser(
    std::string_view json_string,
    const parse_options& parser_options,
    arena& memory) :
      parse_options_(parser_options),
      lex(json_string, parse_options_.lexer),
      memory_(memory) {}

  parser_result parser::make_error_result(
    const parse_error_code code,
    const token_type expected
  ) const {
    return {
      .success = false,
      .error = code,
      .expected = expected,
      .actual = current.type,
      .span = current.span
    };
  }

  parser_result parser::make_success_result() {
    return {
      .success = true,
      .error = parse_error_code::none,
      .expected = token_type::unknown,
      .actual = token_type::unknown,
      .span = {}
    };
  }

  parser_result parser::parse(json_document& out_document) {
    out_document.memory = &memory_;

    advance();

    if (!parse_value(out_document.root)) {
      if (result_.error == parse_error_code::none) {
        result_ = make_error_result(
          parse_error_code::unexpected_token,
          token_type::unknown);
      }
      return result_;
    }

    if (current.type != token_type::end) {
      return make_error_result(
        parse_error_code::unexpected_token,
        token_type::end);
    }

    return make_success_result();
  }

  void parser::advance() {
    if (current.type == token_type::end) {
      return;
    }
    current = lex.next_token();
  }

  bool parser::match(const token_type type) {
    if (current.type != type) {
      return false;
    }

    advance();
    return true;
  }

  bool parser::expect(const token_type type) {
    if (current.type != type) {
      result_ = make_error_result(
        current.type == token_type::end
          ? parse_error_code::unexpected_end
          : parse_error_code::unexpected_token,
        type);

      return false;
    }

    advance();
    return true;
  }

  bool parser::parse_value(json_value& out) {
    switch (current.type) {
      case token_type::left_brace:
        return parse_object(out);

      case token_type::left_bracket:
        return parse_array(out);

      case token_type::string:
        out = json_value::make_string(json_string{
          .raw = current.text,
          .storage = has_escape(current.text)
            ? string_storage::borrowed_raw
            : string_storage::borrowed_unescaped
        });
        advance();
        return true;

      case token_type::number:
        out = json_value::make_number(json_number{
          .raw = current.text
        });
        advance();
        return true;

      case token_type::true_literal:
        out = json_value::make_bool(true);
        advance();
        return true;

      case token_type::false_literal:
        out = json_value::make_bool(false);
        advance();
        return true;

      case token_type::null_literal:
        out = json_value::make_null();
        advance();
        return true;

      default:
        result_ = make_error_result(
          parse_error_code::unexpected_token,
          token_type::unknown);
        return false;
    }
  }

  object_key_lookup_result parser::object_has_key(
    const arena_vector<json_member>& members,
    const json_string& key
  ) const {
    for (std::uint32_t i = 0; i < members.count; ++i) {
      const auto compare_result =
        json_strings_equal_decoded(members.data[i].key, key);

      switch (compare_result) {
        case string_compare_result::decode_failed:
          return object_key_lookup_result::failed(
            parse_error_code::string_decode_failed
          );

        case string_compare_result::equal:
          return object_key_lookup_result::found_duplicate();

        case string_compare_result::not_equal:
          break;
      }
    }

    return object_key_lookup_result::not_found();
  }

  bool parser::parse_object(json_value& out) {
    if (++depth > parse_options_.limits.max_depth) {
      result_ = make_error_result(
        parse_error_code::max_depth_exceeded,
        token_type::left_brace);

      --depth;
      return false;
    }

    if (!expect(token_type::left_brace)) {
      --depth;
      return false;
    }

    if (match(token_type::right_brace)) {
      out = json_value::make_object(json_object{
        .members = nullptr,
        .count = 0
      });

      --depth;
      return true;
    }

    auto* storage = memory_.allocate_array<json_member>(
      parse_options_.limits.max_object_members);

    if (storage == nullptr && parse_options_.limits.max_object_members > 0) {
      result_ = make_error_result(
        parse_error_code::out_of_memory,
        token_type::unknown);

      --depth;
      return false;
    }

    arena_vector<json_member> members{
      .data = storage,
      .count = 0,
      .capacity = parse_options_.limits.max_object_members
    };

    while (true) {
      if (current.type != token_type::string) {
        result_ = make_error_result(
          current.type == token_type::end
            ? parse_error_code::unexpected_end
            : parse_error_code::unexpected_token,
          token_type::string);

        --depth;
        return false;
      }

      const token key_token = current;
      advance();

      if (!expect(token_type::colon)) {
        --depth;
        return false;
      }

      json_value member_value{};

      if (!parse_value(member_value)) {
        --depth;
        return false;
      }

      auto key = json_string{ .raw = key_token.text };

      if (parse_options_.reject_duplicate_keys) {
        const auto lookup_result = object_has_key(members, key);

        if (!lookup_result.success) {
          result_ = make_error_result(
            lookup_result.error,
            token_type::string);

          --depth;
          return false;
        }

        if (lookup_result.found) {
          result_ = make_error_result(
          parse_error_code::duplicate_key,
          token_type::string);

          --depth;
          return false;
        }
      }

      json_member member{
        .key = key,
        .value = member_value
      };

      if (!members.push(member)) {
        result_ = make_error_result(
          parse_error_code::max_object_members_exceeded,
          token_type::unknown);

        --depth;
        return false;
      }

      if (match(token_type::right_brace)) {
        break;
      }

      if (!expect(token_type::comma)) {
        --depth;
        return false;
      }
    }

    out = json_value::make_object(json_object{
      .members = members.data,
      .count = members.count
    });

    --depth;
    return true;
  }

  bool parser::parse_array(json_value& out) {
    if (++depth > parse_options_.limits.max_depth) {
      result_ = make_error_result(
        parse_error_code::max_depth_exceeded,
        token_type::left_bracket);

      --depth;
      return false;
    }

    if (!expect(token_type::left_bracket)) {
      --depth;
      return false;
    }

    auto* storage = memory_.allocate_array<json_value>(
      parse_options_.limits.max_array_items);

    if (storage == nullptr && parse_options_.limits.max_array_items > 0) {
      result_ = make_error_result(
        parse_error_code::out_of_memory,
        token_type::unknown);

      --depth;
      return false;
    }

    arena_vector<json_value> items{
      .data = storage,
      .count = 0,
      .capacity = parse_options_.limits.max_array_items
    };

    if (match(token_type::right_bracket)) {
      out = json_value::make_array(json_array{
        .values = nullptr,
        .count = 0
      });

      --depth;
      return true;
    }

    while (true) {
      json_value item{};

      if (!parse_value(item)) {
        --depth;
        return false;
      }

      if (!items.push(item)) {
        result_ = make_error_result(
          parse_error_code::max_array_items_exceeded,
          token_type::unknown);

        --depth;
        return false;
      }

      if (match(token_type::right_bracket)) {
        break;
      }

      if (!expect(token_type::comma)) {
        --depth;
        return false;
      }
    }

    out = json_value::make_array(json_array{
      .values = items.data,
      .count = items.count
    });

    --depth;
    return true;
  }

  string_compare_result parser::json_strings_equal_decoded(
    const json_string& a,
    const json_string& b
  ) const {
    const std::string_view a_raw = a.raw_unquoted();
    const std::string_view b_raw = b.raw_unquoted();

    const bool a_needs_decode =
      a.storage == string_storage::borrowed_raw ||
      a_raw.find('\\') != std::string_view::npos;

    const bool b_needs_decode =
      b.storage == string_storage::borrowed_raw ||
      b_raw.find('\\') != std::string_view::npos;

    if (!a_needs_decode && !b_needs_decode) {
      return a_raw == b_raw
        ? string_compare_result::equal
        : string_compare_result::not_equal;
    }

    std::string a_scratch;
    std::string b_scratch;

    a_scratch.resize(a_needs_decode ? a_raw.size() : 0);
    b_scratch.resize(b_needs_decode ? b_raw.size() : 0);

    string_decode_result a_decoded = a_needs_decode
      ? decode_json_string(a_raw, a_scratch.data(), a_scratch.size())
      : string_decode_result{true, a_raw};

    string_decode_result b_decoded = b_needs_decode
      ? decode_json_string(b_raw, b_scratch.data(), b_scratch.size())
      : string_decode_result{true, b_raw};

    if (!a_decoded.success || !b_decoded.success) {
      return string_compare_result::decode_failed;
    }

    return a_decoded.value == b_decoded.value
      ? string_compare_result::equal
      : string_compare_result::not_equal;
  }

  bool parser::has_escape(std::string_view text) {
    return text.find('\\') != std::string_view::npos;
  }

  const char * parser::parse_error_code_name(parse_error_code code) {
    switch (code) {
      case sjson::parse_error_code::none:
        return "none";

      case sjson::parse_error_code::unexpected_token:
        return "unexpected_token";

      case sjson::parse_error_code::unexpected_end:
        return "unexpected_end";

      case sjson::parse_error_code::invalid_token:
        return "invalid_token";

      case sjson::parse_error_code::max_depth_exceeded:
        return "max_depth_exceeded";

      case sjson::parse_error_code::max_object_members_exceeded:
        return "max_object_members_exceeded";

      case sjson::parse_error_code::max_array_items_exceeded:
        return "max_array_items_exceeded";

      case sjson::parse_error_code::out_of_memory:
        return "out_of_memory";

      case sjson::parse_error_code::duplicate_key:
        return "duplicate_key";

      case sjson::parse_error_code::string_decode_failed:
        return "duplicate_key";
    }

    return "unknown_parse_error";
  }
}


