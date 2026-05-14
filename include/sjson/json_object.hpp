#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace sjson {
  struct json_value;
  struct json_member;

  struct json_object {
    json_member* members = nullptr;
    std::uint32_t count = 0;



    const json_value* find(const std::string_view key) const;

    json_value* find(std::string_view key);

    // const json_value& at(std::string_view key) const;
    // json_value& at(std::string_view key);

    const json_value* operator[](std::string_view key) const;
    json_value* operator[](std::string_view key);

    bool contains(std::string_view key) const;

    bool empty() const;
  };
}
