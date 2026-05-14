#pragma once
#include "parse_error_code.hpp"

namespace sjson {
  struct object_key_lookup_result {
    bool success = true;
    bool found = false;
    parse_error_code error = parse_error_code::none;

    static object_key_lookup_result not_found() {
      return {
        .success = true,
        .found = false,
        .error = parse_error_code::none
      };
    }

    static object_key_lookup_result found_duplicate() {
      return {
        .success = true,
        .found = true,
        .error = parse_error_code::none
      };
    }

    static object_key_lookup_result failed(parse_error_code error) {
      return {
        .success = false,
        .found = false,
        .error = error
      };
    }
  };
}
