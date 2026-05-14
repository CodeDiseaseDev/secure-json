#pragma once
#include <string_view>

#include "source_span.hpp"
#include "token_type.hpp"

namespace sjson {
  struct token {
    token_type type{};
    std::string_view text{};
    source_span span{};
  };

}
