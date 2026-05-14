#pragma once

#include <sjson/token_type.hpp>
#include <sjson/source_span.hpp>
#include <sjson/parse_error_code.hpp>

namespace sjson {

  struct parser_result {
    bool success = false;

    parse_error_code error = parse_error_code::none;

    token_type expected = token_type::unknown;
    token_type actual = token_type::unknown;

    source_span span{};
  };
}
