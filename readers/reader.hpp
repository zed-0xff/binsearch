#pragma once
#include <cstdint>
#include <inttypes.h> // PRIu64
#include <memory>
#include "../chunk.hpp"
#include "sparse_map.hpp"

class Reader {
    protected:
    uint64_t m_pos = 0;     // next position to read
    uint64_t m_origin = 0;  // where the scan started
    uint64_t m_overlap = 0;
    uint64_t m_stride = 1;
    bool m_first = true;
    SparseMap m_sparse;

    Reader(uint64_t start) : m_pos(start), m_origin(start) {}

    // Finds the next region [pos, end) to read, skipping holes of sparse files.
    // `jumped` is set if there is a gap between m_pos and pos, i.e. the data is not
    // contiguous with the previous chunk and there must be no overlap with it.
    // Returns false if the rest of the file is a hole. `end` may be past the end of file.
    bool next_data_range(uint64_t& pos, uint64_t& end, bool& jumped) {
        uint64_t from = m_pos;
        while (m_sparse.next_data(from, pos, end)) {
            if (pos > m_pos && m_stride > 1) {
                // keep scanning at the same phase as if the hole was read
                pos = m_origin + (pos - m_origin + m_stride - 1) / m_stride * m_stride;
                if (pos >= end) {
                    from = end;
                    continue;
                }
            }
            jumped = pos > m_pos;
            return true;
        }
        return false;
    }

    public:
    virtual ~Reader() {}
    virtual bool next_chunk(Chunk&) = 0;
    virtual const char* name() const = 0;
    virtual std::string to_string() const {
        return std::string(name()) + "{ pos=" + bytes2human(m_pos) + ", overlap=" + bytes2human(m_overlap) + " }";
    }

    virtual void set_overlap(int overlap) {
        m_overlap = overlap;
    }

    // scan step: after skipping a hole, resume at a multiple of it from the start offset
    void set_stride(uint64_t stride) {
        m_stride = stride ? stride : 1;
    }

    // holes of sparse files are not read (they are all zeroes)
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
