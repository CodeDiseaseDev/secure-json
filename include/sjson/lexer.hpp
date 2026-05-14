//
// Created by code on 5/13/26.
//

#pragma once

#include <string>

#include "lexer_options.hpp"
#include "source_position.hpp"
#include "token_type.hpp"

namespace sjson {
  struct token;
  struct source_span;

  class lexer {
    lexer_options options_;

    source_position position{};
    std::string_view input{};

  public:
    lexer(
      std::string_view json_string,
      lexer_options& options);
  private:

    [[nodiscard]] bool is_eof() const;
    [[nodiscard]] char peek() const;
    char advance();

    static bool is_whitespace(char c);
    void skip_whitespace();

    token make_token(token_type type, source_position start, std::size_t length) const;
    static source_span make_span(source_position start, std::size_t length);

    static bool is_digit(char c);
    static bool is_nonzero_digit(char c);
    static bool is_number_start(char c);
    static bool is_number_char(char ch);
    static bool is_letter_char(char ch);

    static bool is_utf8_continuation(unsigned char c);

    bool consume_valid_utf8_sequence(unsigned char first);

    size_t distance_of(source_position start) const;

    bool starts_with(std::string_view text) const;

    bool has_utf8_bom() const;

    bool is_value_boundary(char c);

    token read_unknown_bareword();

    token read_number();
    token read_keyword(std::string_view keyword, token_type type);

    bool consume_escape_sequence();

    bool consume_unicode_escape();

    token read_string();

  public:
    token next_token();

    void consume_utf8_bom_if_allowed();


    void test_lexer(std::string_view input);
  };
}
