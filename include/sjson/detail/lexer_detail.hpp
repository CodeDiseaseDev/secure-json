//
// Created by code on 5/13/26.
//

#ifndef SECURE_JSON_LEXER_DETAIL_H
#define SECURE_JSON_LEXER_DETAIL_H

namespace sjson::lexer_detail {

  constexpr bool is_valid_simple_escape(char c) {
    switch (c) {
      case '"':
      case '\\':
      case '/':
      case 'b':
      case 'f':
      case 'n':
      case 'r':
      case 't':
        return true;

      default:
        return false;
    }
  }

  constexpr bool is_hex_digit(char c) {
    return
      (c >= '0' && c <= '9') ||
      (c >= 'a' && c <= 'f') ||
      (c >= 'A' && c <= 'F');
  }

  constexpr bool is_control_character(char c) {
    return static_cast<unsigned char>(c) < 0x20;
  }

}

#endif //SECURE_JSON_LEXER_DETAIL_H
