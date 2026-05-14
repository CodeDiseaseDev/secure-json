//
// Created by code on 5/13/26.
//

#include <sjson/lexer.hpp>
#include <sjson/token.hpp>
#include <sjson/source_span.hpp>

#include <iostream>

#include "../../include/sjson/detail/lexer_detail.hpp"

sjson::lexer::lexer(
  std::string_view json_string,
  lexer_options &options) :
    options_(options),
    input(json_string) {

  consume_utf8_bom_if_allowed();
}

bool sjson::lexer::is_eof() const {
  return position.index >= input.size();
}

char sjson::lexer::peek() const {
  if (is_eof())
    return '\0';

  return input[position.index];
}

char sjson::lexer::advance() {
  if (is_eof())
    return '\0';

  const char c = input[position.index++];

  if (c == '\n') {
    ++position.line;
    position.column = 1;
  } else {
    ++position.column;
  }

  return c;
}

bool sjson::lexer::is_whitespace(char c) {
  return c == ' ' ||
         c == '\t' ||
         c == '\n' ||
         c == '\r';
}

void sjson::lexer::skip_whitespace() {
  while (!is_eof() && is_whitespace(peek()))
    advance();
}

sjson::token sjson::lexer::make_token(
  const token_type type,
  const source_position start,
  const std::size_t length
) const {
  return token{
    .type = type,
    .text = input.substr(start.index, length),
    .span = source_span{
      .start = start,
      .length = length
    }
  };
}

sjson::source_span sjson::lexer::make_span(
  const source_position start,
  const std::size_t length
) {
  return source_span{
    .start = start,
    .length = length
  };
}

bool sjson::lexer::is_digit(char c) {
  return c >= '0' && c <= '9';
}

bool sjson::lexer::is_nonzero_digit(char c) {
  return c >= '1' && c <= '9';
}

bool sjson::lexer::is_number_start(char c) {
  return c == '-' || is_digit(c);
}

bool sjson::lexer::is_number_char(const char ch) {
  return ch >= '0' && ch <= '9';
}

bool sjson::lexer::is_letter_char(const char ch) {
  return ch >= 'A' && ch <= 'z';
}

bool sjson::lexer::is_utf8_continuation(unsigned char c) {
  return (c & 0xC0) == 0x80;
}

bool sjson::lexer::consume_valid_utf8_sequence(unsigned char first) {
  if (first <= 0x7F) {
    return true;
  }

  if (first < 0xC2 || first > 0xF4) {
    return false;
  }

  auto next = [&]() -> int {
    if (is_eof()) {
      return -1;
    }

    return static_cast<unsigned char>(advance());
  };

  if (first <= 0xDF) {
    const int b1 = next();
    return b1 >= 0 &&
      is_utf8_continuation(static_cast<unsigned char>(b1));
  }

  if (first <= 0xEF) {
    const int b1 = next();
    const int b2 = next();

    if (b1 < 0 || b2 < 0) {
      return false;
    }

    const auto u1 = static_cast<unsigned char>(b1);
    const auto u2 = static_cast<unsigned char>(b2);

    if (!is_utf8_continuation(u1) ||
        !is_utf8_continuation(u2)) {
      return false;
        }

    if (first == 0xE0 && u1 < 0xA0) {
      return false;
    }

    if (first == 0xED && u1 >= 0xA0) {
      return false;
    }

    return true;
  }

  const int b1 = next();
  const int b2 = next();
  const int b3 = next();

  if (b1 < 0 || b2 < 0 || b3 < 0) {
    return false;
  }

  const auto u1 = static_cast<unsigned char>(b1);
  const auto u2 = static_cast<unsigned char>(b2);
  const auto u3 = static_cast<unsigned char>(b3);

  if (!is_utf8_continuation(u1) ||
      !is_utf8_continuation(u2) ||
      !is_utf8_continuation(u3)) {
    return false;
  }

  if (first == 0xF0 && u1 < 0x90) {
    return false;
  }

  if (first == 0xF4 && u1 > 0x8F) {
    return false;
  }

  return true;
}

size_t sjson::lexer::distance_of(
  source_position start) const {

  if (start.index > position.index) {
#ifndef NDEBUG
    std::abort();
#endif
    return 0;
  }

  return position.index - start.index;
}

bool sjson::lexer::starts_with(std::string_view text) const {
  const std::size_t remaining = input.size() - position.index;

  if (text.size() > remaining) {
    return false;
  }

  return input.substr(position.index, text.size()) == text;
}

bool sjson::lexer::has_utf8_bom() const {
  return input.size() >= 3 &&
         static_cast<unsigned char>(input[0]) == 0xEF &&
         static_cast<unsigned char>(input[1]) == 0xBB &&
         static_cast<unsigned char>(input[2]) == 0xBF;
}

bool sjson::lexer::is_value_boundary(char c) {
  return is_whitespace(c) ||
         c == ',' ||
         c == '}' ||
         c == ']' ||
         c == '\0';
}

sjson::token sjson::lexer::read_unknown_bareword() {
  const source_position start = position;

  while (!is_eof() && !is_value_boundary(peek())) {
    advance();
  }

  return make_token(
    token_type::unknown,
    start, distance_of(start));
}

sjson::token sjson::lexer::read_number() {
  const source_position start = position;

  // Optional minus.
  if (peek() == '-') {
    advance();

    // "-" alone is not a valid number.
    if (is_eof()) {
      return make_token(token_type::unknown, start, distance_of(start));
    }
  }

  // Integer part.
  if (peek() == '0') {
    advance();

    // Leading zeroes are invalid: 01, 0123, etc.
    if (!is_eof() && is_digit(peek())) {
      while (!is_eof() && !is_value_boundary(peek())) {
        advance();
      }

      return make_token(token_type::unknown, start, distance_of(start));
    }
  } else if (is_nonzero_digit(peek())) {
    while (!is_eof() && is_digit(peek())) {
      advance();
    }
  } else {
    // No valid integer part after optional '-'.
    return make_token(token_type::unknown, start, distance_of(start));
  }

  // Fractional part.
  if (!is_eof() && peek() == '.') {
    advance();

    // Must have at least one digit after dot.
    if (is_eof() || !is_digit(peek())) {
      while (!is_eof() && !is_value_boundary(peek())) {
        advance();
      }

      return make_token(token_type::unknown, start, distance_of(start));
    }

    while (!is_eof() && is_digit(peek())) {
      advance();
    }
  }

  // Exponent part.
  if (!is_eof() && (peek() == 'e' || peek() == 'E')) {
    advance();

    if (!is_eof() && (peek() == '+' || peek() == '-')) {
      advance();
    }

    // Must have at least one digit after e/E and optional sign.
    if (is_eof() || !is_digit(peek())) {
      while (!is_eof() && !is_value_boundary(peek())) {
        advance();
      }

      return make_token(token_type::unknown, start, distance_of(start));
    }

    while (!is_eof() && is_digit(peek())) {
      advance();
    }
  }

  // If the next char is not a legal boundary, the whole thing is invalid.
  // Catches stuff like 123abc, 1.2.3, 1e5x.
  if (!is_value_boundary(peek())) {
    while (!is_eof() && !is_value_boundary(peek())) {
      advance();
    }

    return make_token(token_type::unknown, start, distance_of(start));
  }

  return make_token(token_type::number, start, distance_of(start));
}

sjson::token sjson::lexer::read_keyword(
  const std::string_view keyword,
  const token_type type
) {
  const source_position start = position;

  if (!starts_with(keyword)) {
    // Not the expected literal. Consume the whole invalid bareword
    // so it becomes one unknown token.

    return read_unknown_bareword();
  }

  for (std::size_t i = 0; i < keyword.size(); ++i) {
    advance();
  }

  // *peek* only, do not advance here
  const char next = peek();


  // verify that the value is followed
  // by a valid value boundary.
  if (!is_value_boundary(next)) {
    while (!is_eof() && !is_value_boundary(peek())) {
      advance();
    }

    return make_token(
      token_type::unknown,
      start, distance_of(start));
  }

  // keyword consumed, done.
  return make_token(
    type, start, distance_of(start));
}

bool sjson::lexer::consume_escape_sequence() {
  if (is_eof()) {
    return false;
  }

  const char escaped = advance();

  if (lexer_detail::is_valid_simple_escape(escaped)) {
    return true;
  }

  if (escaped == 'u') {
    return consume_unicode_escape();
  }

  return false;
}

bool sjson::lexer::consume_unicode_escape() {
  for (int i = 0; i < 4; ++i) {
    if (is_eof()) {
      return false;
    }

    const char c = advance();

    if (!lexer_detail::is_hex_digit(c)) {
      return false;
    }
  }

  return true;
}

sjson::token sjson::lexer::read_string() {
  const source_position start = position;
  const char quote = advance();

  if (quote != '"') {
    return make_token(token_type::unknown, start, 1);
  }

  while (!is_eof()) {
    const char c = advance();
    const auto byte = static_cast<unsigned char>(c);

    if (c == quote) {
      return make_token(
        token_type::string,
        start,
        distance_of(start)
      );
    }

    if (byte >= 0x80) {
      if (!options_.allow_raw_utf8) {
        return make_token(
          token_type::unknown,
          start,
          distance_of(start)
        );
      }

      if (!consume_valid_utf8_sequence(byte)) {
        return make_token(
          token_type::unknown,
          start,
          distance_of(start)
        );
      }

      continue;
    }

    if (lexer_detail::is_control_character(c)) {
      return make_token(
        token_type::unknown,
        start,
        distance_of(start)
      );
    }

    if (c == '\\' && !consume_escape_sequence()) {
      return make_token(
        token_type::unknown,
        start,
        distance_of(start)
      );
    }
  }

  return make_token(
    token_type::unknown,
    start,
    distance_of(start)
  );
}

sjson::token sjson::lexer::next_token() {
  skip_whitespace();

  const source_position start = position;

  if (is_eof()) {
    return make_token(
      token_type::end,
      start, 0);
  }

  switch (peek()) {
    case '{': advance(); return make_token(token_type::left_brace, start, 1);
    case '}': advance(); return make_token(token_type::right_brace, start, 1);
    case '[': advance(); return make_token(token_type::left_bracket, start, 1);
    case ']': advance(); return make_token(token_type::right_bracket, start, 1);
    case ':': advance(); return make_token(token_type::colon, start, 1);
    case ',': advance(); return make_token(token_type::comma, start, 1);

    case 't': return read_keyword("true", token_type::true_literal);
    case 'f': return read_keyword("false", token_type::false_literal);
    case 'n': return read_keyword("null", token_type::null_literal);

    case '"':
    case '\'': return read_string();

    default:
      if (is_number_start(peek())) {
        return read_number();
      }

      advance();
      return make_token(token_type::unknown, start, 1);
  }
}

void sjson::lexer::consume_utf8_bom_if_allowed() {
  if (!options_.allow_utf8_bom) {
    return;
  }

  if (has_utf8_bom()) {
    position.index = 3;
  }
}

void sjson::lexer::test_lexer(
  std::string_view input_str) {

  input = input_str;
  skip_whitespace();

  token t{};

  while (t.type != token_type::end) {
    t = next_token();

    std::cout
      << '['
      << token_type_name(t.type)
      << ": \""
      << t.text
      << "\"]\n";
  }
  // std::cout << std::endl;
}

