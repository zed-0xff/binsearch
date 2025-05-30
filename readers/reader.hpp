#pragma once
#include <cstdint>
#include <inttypes.h> // PRIu64
#include <memory>
#include "../chunk.hpp"

class Reader {
    protected:
    uint64_t m_pos = 0;
    uint64_t m_overlap = 0;
    bool m_first = true;

    Reader(uint64_t start) : m_pos(start) {}

    public:
    virtual ~Reader() {}
    virtual bool next_chunk(Chunk&) = 0;
    virtual const char* name() const = 0;
    virtual std::string to_string() const {
        char buf[0x100];
        snprintf(buf, sizeof(buf), "%s{ pos=0x%" PRIx64 ", overlap=0x%" PRIx64 "}", name(), m_pos, m_overlap);
        return buf;
    }

    virtual void set_overlap(int overlap) {
        m_overlap = overlap;
    }

    static std::unique_ptr<Reader> create(const std::string& path, uint64_t start = 0, uint64_t align = 0);
};

#include "mmap_reader.hpp"
#include "simple_reader.hpp"
#include "aligned_reader.hpp"

std::unique_ptr<Reader> Reader::create(const std::string& path, uint64_t start, uint64_t align) {
    try {
        return std::make_unique<MMapReader>(path, start);
    } catch (const std::exception& e) {
        return align >= 1 ? std::make_unique<AlignedReader>(path, start, align) : std::make_unique<SimpleReader>(path, start);
    }
}
