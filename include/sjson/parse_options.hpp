#pragma once
#include "lexer_options.hpp"
#include "parse_limits.hpp"

namespace sjson {
  struct parse_options {
    parse_limits limits{};
    lexer_options lexer{};
    bool reject_duplicate_keys = true;
  };
}
