#pragma once
#include "json_value.hpp"

namespace sjson {
  struct json_member {
    json_string key;
    json_value value;
  };
}
