//
// Created by code on 5/14/26.
//

#include <cstddef>
#include <cstdint>
#include <sjson/arena.hpp>

void* sjson::arena::allocate(std::size_t size, std::size_t alignment) {
  const std::size_t current = reinterpret_cast<std::uintptr_t>(data_ + offset_);
  const std::size_t aligned = (current + alignment - 1) & ~(alignment - 1);
  const std::size_t padding = aligned - current;

  if (padding > capacity_ - offset_) {
    return nullptr;
  }

  const std::size_t after_padding = offset_ + padding;

  if (size > capacity_ - after_padding) {
    return nullptr;
  }

  offset_ = after_padding + size;
  return data_ + after_padding;


  // const std::size_t next_offset = offset_ + padding + size;
  //
  // if (next_offset > capacity_) {
  //   return nullptr;
  // }
  //
  // offset_ = next_offset;
  // return reinterpret_cast<void*>(aligned);
}
