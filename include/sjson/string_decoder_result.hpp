#pragma once
#include <string_view>


namespace sjson {
  struct string_decode_result {
    bool success = false;
    std::string_view value{};
  };
}
