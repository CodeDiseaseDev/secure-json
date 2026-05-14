#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace sjson {
    class arena {
    public:
        arena(void* memory, std::size_t size)
          : data_(static_cast<std::byte*>(memory)),
            capacity_(size) {}

        void* allocate(
            std::size_t size,
            std::size_t alignment = alignof(std::max_align_t)
        );

        template <typename T>
        T* allocate_one() {
            void* memory = allocate(sizeof(T), alignof(T));

            if (memory == nullptr) {
                return nullptr;
            }

            return static_cast<T*>(memory);
        }

        template <typename T>
        T* allocate_array(std::size_t count) {
            if (count == 0) {
                return nullptr;
            }

            if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
                return nullptr;
            }

            void* memory = allocate(sizeof(T) * count, alignof(T));

            if (memory == nullptr) {
                return nullptr;
            }

            return static_cast<T*>(memory);
        }

        [[nodiscard]] std::size_t used() const { return offset_; }
        [[nodiscard]] std::size_t capacity() const { return capacity_; }
        [[nodiscard]] std::size_t remaining() const { return capacity_ - offset_; }

    private:
        std::byte* data_ = nullptr;
        std::size_t capacity_ = 0;
        std::size_t offset_ = 0;
    };
}

