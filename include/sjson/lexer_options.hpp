#pragma once
#include <cstdint>

namespace sjson {
  struct lexer_options {
    std::uint32_t max_string_bytes = 4096;
    std::uint32_t max_number_bytes = 128;
    bool allow_raw_utf8 = true;
    bool allow_utf8_bom = false;
  };
}
