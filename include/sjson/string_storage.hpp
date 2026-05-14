#pragma once
#include <cstdint>

namespace sjson {
  enum class string_storage : std::uint8_t {
    borrowed_raw,
    borrowed_unescaped,
    arena_decoded
  };
}
