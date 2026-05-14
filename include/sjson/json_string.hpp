#pragma once
#include <string_view>

#include "string_storage.hpp"

namespace sjson {
  struct json_string {
    std::string_view raw{};
    string_storage storage = string_storage::borrowed_raw;



    std::string_view raw_unquoted() const {
      if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"') {
        return raw.substr(1, raw.size() - 2);
      }

      return raw;
    }

    bool contains_escape() const {
      return raw.find('\\') != std::string_view::npos;
    }

    bool needs_decoding() const {
      return storage == string_storage::borrowed_raw ||
        contains_escape();
    }
  };
}

