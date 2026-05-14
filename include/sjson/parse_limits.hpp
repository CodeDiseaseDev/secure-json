#pragma once

#include <cstdint>

namespace sjson {

  struct parse_limits {
    std::uint32_t max_depth = 32;
    std::uint32_t max_object_members = 64;
    std::uint32_t max_array_items = 128;
    std::uint32_t max_string_bytes = 4096;
    std::uint32_t max_number_bytes = 128;
  };

}
