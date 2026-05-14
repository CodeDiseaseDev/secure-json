//
// Created by code on 5/14/26.
//
#include <cstdint>
#include <sjson/json_value.hpp>
#include <sjson/json_array.hpp>


const sjson::json_value& sjson::json_array::operator[](const std::uint32_t index) const {
  return values[index];
}

sjson::json_value& sjson::json_array::operator[](const std::uint32_t index) {
  return values[index];
}