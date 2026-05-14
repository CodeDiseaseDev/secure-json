#pragma once

#include <cstddef>
#include <cstdint>

namespace sjson {
  struct source_position {
    std::size_t index = 0;
    std::uint32_t line = 1;
    std::uint32_t column = 1;
  };

}
