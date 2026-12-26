#include "reader.hpp"
#include "../file_or_dev_size.hpp"
#include <fcntl.h>
#include <unistd.h>

#include <sys/mman.h>

class MMapReader : public Reader {
    int m_fd;
    char* m_data, *m_gc, *m_end;
    size_t m_filesize, m_map_size, m_start;

    const size_t CHUNK_SIZE = 128 * 1024 * 1024;

public:
    MMapReader(const std::string& path, uint64_t start = 0) : Reader(start) {
        m_fd = open(path.c_str(), O_RDONLY);
        if (m_fd < 0) throw std::runtime_error("Cannot open file");

        m_sparse.init(m_fd);

        m_filesize = getFileOrDeviceSize(m_fd);
        if (m_filesize == 0) throw std::runtime_error("MMapReader(): getFileOrDeviceSize returned 0");

        int flags = MAP_SHARED;
#ifdef MAP_NORESERVE
        // MAP_NORESERVE (linux)
        // Do not reserve swap space for this mapping.  When swap space is reserved, one has the guarantee that it is possible to modify the mapping.
        // When swap space is not reserved one might get SIGSEGV upon a write if no physical memory is available.
        flags |= MAP_NORESERVE;
#endif
        m_map_size = m_filesize - start;
        m_start = start;
        m_data = (char*)mmap(nullptr, m_map_size, PROT_READ, flags, m_fd, start);
        m_gc = m_data;
        m_end = m_data + m_map_size;
        if (m_data == MAP_FAILED) {
            close(m_fd);
            throw std::runtime_error("MMapReader(): mmap failed");
        }
        madvise(m_data, m_map_size, MADV_DONTNEED);   // disable caching
        madvise(m_data, m_map_size, MADV_SEQUENTIAL);
    }

    const char* name() const override {
        return "MMap";
    }

    bool next_chunk(Chunk& chunk) override {
        if (m_pos >= m_filesize) {
            return false; // no more data
        }

        uint64_t pos, end;
        bool jumped;
        if (!next_data_range(pos, end, jumped)) {
            return false; // the rest of the file is a hole
        }
        const uint64_t len = std::min<uint64_t>(std::min<uint64_t>(end, m_filesize) - pos, CHUNK_SIZE);

        // re-scan the tail of the previous chunk, unless there is a gap after it
        uint64_t begin = pos;
        if (!m_first && !jumped) {
            begin -= std::min<uint64_t>(m_overlap, pos - m_start);
        }
        m_first = false;

        chunk.data = m_data + (begin - m_start);
        chunk.pos = begin;
        chunk.size = pos + len - begin;
        m_pos = pos + len;

        // unmap what is already behind us (can be more than one chunk after a hole)
        while ((chunk.data - m_gc) >= CHUNK_SIZE) {
            munmap(m_gc, CHUNK_SIZE);
            m_gc += CHUNK_SIZE;
        }
        return true;
    }

    ~MMapReader() {
        if (m_gc != MAP_FAILED) {
            munmap(m_gc, m_end - m_gc);
        }
        if (m_fd >= 0) {
            close(m_fd);
        }
    }
};

