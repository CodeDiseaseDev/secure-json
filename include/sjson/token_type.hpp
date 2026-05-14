//
// Created by code on 5/13/26.
//

#pragma once
#include <cstdint>

namespace sjson {
  enum class token_type : std::uint8_t {
    left_brace,
    right_brace,
    left_bracket,
    right_bracket,
    colon,
    comma,
    string,
    number,
    true_literal,
    false_literal,
    null_literal,
    unknown,
    end
  };

  constexpr std::string_view token_type_name(token_type type) {
    switch (type) {
      case token_type::left_brace: return "left_brace";
      case token_type::right_brace: return "right_brace";
      case token_type::left_bracket: return "left_bracket";
      case token_type::right_bracket: return "right_bracket";
      case token_type::colon: return "colon";
      case token_type::comma: return "comma";

      case token_type::string: return "string";
      case token_type::number: return "number";
      case token_type::true_literal: return "true_literal";
      case token_type::false_literal: return "false_literal";
      case token_type::null_literal: return "null_literal";

      case token_type::end: return "end";
      case token_type::unknown: return "unknown";
    }

    return "invalid";
  }
}
