#pragma once

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <ostream>
#include <string>
#include <string_view>

#include "parser_result.hpp"
#include "parse_error_code.hpp"

namespace sjson {

  struct error_print_options {
    bool use_color = true;
    bool show_source_name = false;
    std::string_view source_name = "<input>";
  };

  namespace detail {

    inline std::string_view red(bool color) {
      return color ? "\033[31m" : "";
    }

    inline std::string_view bold_red(bool color) {
      return color ? "\033[1;31m" : "";
    }

    inline std::string_view cyan(bool color) {
      return color ? "\033[36m" : "";
    }

    inline std::string_view dim(bool color) {
      return color ? "\033[2m" : "";
    }

    inline std::string_view reset(bool color) {
      return color ? "\033[0m" : "";
    }

    inline bool is_control_char(char c) {
      const unsigned char uc = static_cast<unsigned char>(c);
      return uc < 0x20 || uc == 0x7F;
    }

    inline std::string printable_line(std::string_view line) {
      std::string result;

      for (char c : line) {
        switch (c) {
          case '\t':
            result += "    ";
            break;

          case '\r':
            result += "\\r";
            break;

          default:
            if (is_control_char(c)) {
              result += '?';
            } else {
              result += c;
            }
            break;
        }
      }

      return result;
    }

    inline std::size_t printable_column_offset(std::string_view line,
                                               std::size_t byte_offset) {
      std::size_t visual = 0;

      const std::size_t count = std::min(byte_offset, line.size());
      for (std::size_t i = 0; i < count; ++i) {
        visual += line[i] == '\t' ? 4 : 1;
      }

      return visual;
    }

  } // namespace detail

  inline void print_error(std::string_view source,
                          const parser_result& result,
                          std::ostream& out = std::cerr,
                          error_print_options options = {}) {
    const std::size_t pos =
      std::min(result.span.start.index, source.size());

    std::size_t line = 1;
    std::size_t column = 1;
    std::size_t line_start = 0;

    for (std::size_t i = 0; i < pos; ++i) {
      if (source[i] == '\n') {
        ++line;
        column = 1;
        line_start = i + 1;
      } else {
        ++column;
      }
    }

    std::size_t line_end = source.find('\n', line_start);
    if (line_end == std::string_view::npos) {
      line_end = source.size();
    }

    const std::string_view raw_line =
      source.substr(line_start, line_end - line_start);

    const std::string display_line = detail::printable_line(raw_line);

    const std::size_t byte_offset = pos - line_start;
    const std::size_t caret_offset =
      detail::printable_column_offset(raw_line, byte_offset);

    std::size_t underline_len = 1;

    if (result.span.length > 0) {
      const std::size_t max_len_from_start = source.size() - pos;

      const std::size_t clamped_length =
        std::min(result.span.length, max_len_from_start);

      const std::size_t span_end =
        std::min(pos + clamped_length, line_end);

      const std::size_t raw_len =
        span_end > pos ? span_end - pos : 1;

      underline_len =
        std::max<std::size_t>(
          1,
          detail::printable_column_offset(
            raw_line.substr(byte_offset),
            raw_len
          )
        );
    }

    const std::string line_number = std::to_string(line);
    const std::size_t gutter_width = line_number.size();

    out << detail::bold_red(options.use_color)
        << "error"
        << detail::reset(options.use_color)
        << ": "
        << to_string(result.error)
        << '\n';

    out << detail::dim(options.use_color)
        << "  --> ";

    if (options.show_source_name) {
      out << options.source_name << ':';
    }

    out << line << ':' << column
        << "  byte " << pos
        << detail::reset(options.use_color)
        << '\n';

    out << detail::cyan(options.use_color)
        << std::string(gutter_width, ' ')
        << " |"
        << detail::reset(options.use_color)
        << '\n';

    out << detail::cyan(options.use_color)
        << line_number
        << " | "
        << detail::reset(options.use_color)
        << display_line
        << '\n';

    out << detail::cyan(options.use_color)
        << std::string(gutter_width, ' ')
        << " | "
        << detail::reset(options.use_color)
        << std::string(caret_offset, ' ')
        << detail::bold_red(options.use_color)
        << '^'
        << std::string(underline_len > 0 ? underline_len - 1 : 0, '~')
        << detail::reset(options.use_color)
        << '\n';
  }

} // namespace sjson