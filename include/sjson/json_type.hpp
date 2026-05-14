#pragma once
#include <cstdint>

namespace sjson {
  enum class json_type : std::uint8_t {
    null,
    boolean,
    number,
    string,
    array,
    object
  };

}