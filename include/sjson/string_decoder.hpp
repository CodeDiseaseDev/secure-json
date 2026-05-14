#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "string_decoder_result.hpp"

namespace sjson {
  string_decode_result decode_json_string(
    std::string_view raw,
    char* output,
    std::size_t output_capacity
  );

}
