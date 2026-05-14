#pragma once

#include <cstdint>

namespace sjson {

  template <typename T>
  struct arena_vector {
    T* data = nullptr;
    std::uint32_t count = 0;
    std::uint32_t capacity = 0;

    bool push(const T& value) {
      if (data == nullptr || count >= capacity) {
        return false;
      }

      data[count++] = value;
      return true;
    }

    bool empty() const {
      return count == 0;
    }

    T* begin() { return data; }
    T* end() { return data + count; }

    const T* begin() const { return data; }
    const T* end() const { return data + count; }
  };

}