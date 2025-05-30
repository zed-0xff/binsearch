#pragma once
#include <cstdint>
#include <cstddef>

struct Chunk {
    uint64_t pos = 0;     // Position in the file
    size_t size = 0;      // Size of the chunk
    char* data = nullptr; // Pointer to the chunk data

    Chunk() = default;
    Chunk(uint64_t p, size_t s, char* d) : pos(p), size(s), data(d) {}

    explicit operator bool() const {
        return data != nullptr && size > 0;
    }
};
