#pragma once
#include "source_position.hpp"

namespace sjson {
  struct source_span {
    source_position start{};
    std::size_t length = 0;
  };

}
