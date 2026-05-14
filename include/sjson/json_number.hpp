#pragma once
#include <string_view>

#include "number_kind.hpp"
#include "number_parse_result.hpp"

// #include "number_parse_result.hpp"

namespace sjson {
  struct json_number {
    std::string_view raw{};

    i64_result as_i64() const;
    u64_result as_u64() const;
    double_result as_double() const;

    number_kind kind() const;
  };
}
