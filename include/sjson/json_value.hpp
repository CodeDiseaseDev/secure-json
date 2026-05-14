#pragma once
#include "json_array.hpp"
#include "json_number.hpp"
#include "json_string.hpp"
#include "json_type.hpp"
#include "json_object.hpp"

namespace sjson {

  struct json_value {
    json_type type{json_type::null};

    union {
      bool bool_value;
      json_number number_value;
      json_string string_value;
      json_array array_value;
      json_object object_value;
    };

    bool is_string() const {
      return type == json_type::string;
    }

    bool is_object() const {
      return type == json_type::object;
    }

    const json_string& as_string() const {
      // Later this should assert or return a result/error.
      return string_value;
    }

    const json_object& as_object() const {
      return object_value;
    }

    static json_value make_array(json_array array) {
      return json_value{
        .type = json_type::array,
        .array_value = array
      };
    }

    static json_value make_object(json_object json_object) {
      return json_value{
        .type = json_type::object,
        .object_value = json_object
      };
    }
    static json_value make_string(json_string json_string) {
      return json_value{
        .type = json_type::string,
        .string_value = json_string
      };
    }
    static json_value make_number(json_number json_number) {
      return json_value{
        .type = json_type::number,
        .number_value = json_number
      };
    }
    static json_value make_bool(bool cond) {
      return json_value{
        .type = json_type::boolean,
        .bool_value = cond
      };
    }
    static json_value make_null() {
      return json_value{
        .type = json_type::null,
      };
    }
  };
}
