#include <sjson/string_decoder.hpp>

namespace {

  bool is_high_surrogate(std::uint32_t value) {
    return value >= 0xD800 && value <= 0xDBFF;
  }

  bool is_low_surrogate(std::uint32_t value) {
    return value >= 0xDC00 && value <= 0xDFFF;
  }

  bool is_surrogate(std::uint32_t value) {
    return value >= 0xD800 && value <= 0xDFFF;
  }

  bool is_valid_unicode_scalar(std::uint32_t value) {
    return value <= 0x10FFFF && !is_surrogate(value);
  }

  bool is_hex_digit(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
  }

  bool hex_value(char c, std::uint32_t& out) {
    if (c >= '0' && c <= '9') {
      out = static_cast<std::uint32_t>(c - '0');
      return true;
    }

    if (c >= 'a' && c <= 'f') {
      out = static_cast<std::uint32_t>(10 + (c - 'a'));
      return true;
    }

    if (c >= 'A' && c <= 'F') {
      out = static_cast<std::uint32_t>(10 + (c - 'A'));
      return true;
    }

    out = 0;
    return false;
  }

  bool read_hex4(std::string_view raw,
                 std::size_t& i,
                 std::uint32_t& out) {
    if (i + 4 >= raw.size()) {
      return false;
    }

    std::uint32_t value = 0;

    for (int j = 0; j < 4; ++j) {
      const char h = raw[++i];

      if (!is_hex_digit(h)) {
        return false;
      }


      if (std::uint32_t hex; hex_value(h, hex)) {
        value = (value << 4) | hex;
      }
      else {
        return false;
      }


    }

    out = value;
    return true;
  }

  std::uint32_t combine_surrogates(std::uint32_t high,
                                   std::uint32_t low) {
    return 0x10000 +
      (((high - 0xD800) << 10) | (low - 0xDC00));
  }

}

namespace sjson {
  static bool is_hex_digit(char c) {
    return
      (c >= '0' && c <= '9') ||
      (c >= 'a' && c <= 'f') ||
      (c >= 'A' && c <= 'F');
  }

  static std::uint32_t hex_value(char c) {
    if (c >= '0' && c <= '9') return static_cast<std::uint32_t>(c - '0');
    if (c >= 'a' && c <= 'f') return static_cast<std::uint32_t>(10 + c - 'a');
    if (c >= 'A' && c <= 'F') return static_cast<std::uint32_t>(10 + c - 'A');
    return 0;
  }

  bool append_utf8(std::uint32_t codepoint,
                   char* output,
                   std::size_t output_capacity,
                   std::size_t& written) {

    if (codepoint > 0x10FFFF ||
       (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
      return false;
    }

    if (codepoint <= 0x7F) {
      if (written + 1 > output_capacity) return false;

      output[written++] = static_cast<char>(codepoint);
      return true;
    }

    if (codepoint <= 0x7FF) {
      if (written + 2 > output_capacity) return false;

      output[written++] = static_cast<char>(0xC0 | (codepoint >> 6));
      output[written++] = static_cast<char>(0x80 | (codepoint & 0x3F));
      return true;
    }

    if (codepoint <= 0xFFFF) {
      if (written + 3 > output_capacity) return false;

      output[written++] = static_cast<char>(0xE0 | (codepoint >> 12));
      output[written++] = static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
      output[written++] = static_cast<char>(0x80 | (codepoint & 0x3F));
      return true;
    }

    if (written + 4 > output_capacity) return false;

    output[written++] = static_cast<char>(0xF0 | (codepoint >> 18));
    output[written++] = static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
    output[written++] = static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
    output[written++] = static_cast<char>(0x80 | (codepoint & 0x3F));
    return true;
  }

  string_decode_result decode_json_string(
    std::string_view raw,
    char* output,
    std::size_t output_capacity
  ) {
    std::size_t written = 0;

    for (std::size_t i = 0; i < raw.size(); ++i) {
      const char c = raw[i];

      if (c != '\\') {
        if (written + 1 > output_capacity) {
          return {};
        }

        output[written++] = c;
        continue;
      }

      if (++i >= raw.size()) {
        return {};
      }

      const char escaped = raw[i];

      switch (escaped) {
        case '"':
        case '\\':
        case '/':
          if (written + 1 > output_capacity) return {};
          output[written++] = escaped;
          break;

        case 'b':
          if (written + 1 > output_capacity) return {};
          output[written++] = '\b';
          break;

        case 'f':
          if (written + 1 > output_capacity) return {};
          output[written++] = '\f';
          break;

        case 'n':
          if (written + 1 > output_capacity) return {};
          output[written++] = '\n';
          break;

        case 'r':
          if (written + 1 > output_capacity) return {};
          output[written++] = '\r';
          break;

        case 't':
          if (written + 1 > output_capacity) return {};
          output[written++] = '\t';
          break;

        case 'u': {
          std::uint32_t codepoint = 0;

          if (!read_hex4(raw, i, codepoint)) {
            return {};
          }

          if (is_high_surrogate(codepoint)) {
            // A high surrogate must be followed immediately by another \uXXXX.
            if (i + 2 >= raw.size() || raw[i + 1] != '\\' || raw[i + 2] != 'u') {
              return {};
            }

            // Move to the 'u'. read_hex4() expects i to point at 'u',
            // then advances over the four hex digits.
            i += 2;

            std::uint32_t low = 0;
            if (!read_hex4(raw, i, low)) {
              return {};
            }

            if (!is_low_surrogate(low)) {
              return {};
            }

            codepoint = combine_surrogates(codepoint, low);
          } else if (is_low_surrogate(codepoint)) {
            // Low surrogate without preceding high surrogate.
            return {};
          }

          if (!is_valid_unicode_scalar(codepoint)) {
            return {};
          }

          if (!append_utf8(codepoint, output, output_capacity, written)) {
            return {};
          }

          break;
        }

        default:
          return {};
      }
    }

    return {
      .success = true,
      .value = std::string_view(output, written)
    };
  }
}