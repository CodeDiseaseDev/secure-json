#pragma once
#include "json_value.hpp"

namespace sjson {
  class arena;

  struct json_document {
    arena* memory = nullptr;
    json_value root{};
  };
}
