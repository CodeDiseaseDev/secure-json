#pragma once
#include <span>

// #include "json_value.hpp"

namespace sjson {
  struct json_value;

  struct json_array {
    json_value* values = nullptr;
    std::uint32_t count = 0;

    const json_value& operator[](const std::uint32_t index) const;

    json_value& operator[](const std::uint32_t index);

    bool empty() const {
      return count == 0;
    }
  };


}
