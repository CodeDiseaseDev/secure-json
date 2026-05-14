#pragma once
#include <cstdint>

#include "number_error.hpp"

namespace sjson {
  struct i64_result {
    bool success = false;
    number_error error = number_error::none;
    std::int64_t value = 0;
  };

  struct u64_result {
    bool success = false;
    number_error error = number_error::none;
    std::uint64_t value = 0;
  };

  struct double_result {
    bool success = false;
    number_error error = number_error::none;
    double value = 0.0;
  };

}
