//
// Created by code on 5/14/26.
//
#include <sjson/json_object.hpp>
#include <sjson/json_member.hpp>

#ifndef NDEBUG
#include <cassert>
#endif

const sjson::json_value* sjson::json_object::find(
  std::string_view key) const {

#ifndef NDEBUG
  assert(members != nullptr || count == 0);
#endif

  if (members == nullptr) {
    return nullptr;
  }

  for (std::uint32_t i = 0; i < count; ++i) {
    const json_member& member = members[i];

    if (member.key.raw == key) {
      return &member.value;
    }
  }

  return nullptr;
}

sjson::json_value* sjson::json_object::find(
  std::string_view key) {

#ifndef NDEBUG
  assert(members != nullptr || count == 0);
#endif

  if (members == nullptr) {
    return nullptr;
  }

  for (std::uint32_t i = 0; i < count; ++i) {
    json_member& member = members[i];

    if (member.key.raw == key) {
      return &member.value;
    }
  }

  return nullptr;
}

// const sjson::json_value & sjson::json_object::at(std::string_view key) const {
//
// }
//
// sjson::json_value & sjson::json_object::at(std::string_view key) {
//
// }

const sjson::json_value* sjson::json_object::operator[](
  std::string_view key) const {

  return find(key);
}

sjson::json_value* sjson::json_object::operator[](
  std::string_view key) {

  return find(key);
}

bool sjson::json_object::contains(
  std::string_view key) const {

  return find(key) != nullptr;
}

bool sjson::json_object::empty() const {
  return count == 0;
}
