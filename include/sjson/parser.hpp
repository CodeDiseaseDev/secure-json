#pragma once
#include "arena_vector.hpp"
#include "json_member.hpp"
#include "lexer.hpp"
#include "object_key_lookup_result.hpp"
#include "parser_result.hpp"
#include "parse_limits.hpp"
#include "parse_options.hpp"
#include "string_compare_result.hpp"
#include "token.hpp"

namespace sjson {
  struct json_string;
  struct json_value;
  struct json_document;
  class arena;

  class parser {
  public:
    explicit parser(
      std::string_view json_string,
      const parse_options& parser_options,
      arena& memory);

    static parser_result make_success_result();
    [[nodiscard]] parser_result make_error_result(
      parse_error_code code, token_type expected) const;

    parser_result parse(json_document& out_document);

  private:
    parse_options parse_options_;
    lexer lex;

    arena& memory_;

    token current{};
    std::size_t depth = 0;
    std::size_t max_depth = 32;
    parser_result result_{};

    // parse_limits limits_{};


    void advance();

    bool match(token_type type);
    bool expect(token_type type);

    bool parse_value(json_value& out);

    object_key_lookup_result object_has_key(const arena_vector<json_member> &members, const json_string &key) const;

    bool parse_object(json_value& out);
    bool parse_array(json_value& out);

    string_compare_result json_strings_equal_decoded(const json_string &a, const json_string &b) const;

  public:
    static bool has_escape(std::string_view text);

    static const char* parse_error_code_name(sjson::parse_error_code code);
  };
}
