#include "reader.hpp"
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <vector>

class SimpleReader : public Reader {
    protected:
    int m_fd;
    static constexpr size_t BUF_SIZE = 32 * 1024 * 1024;
    std::vector<char> m_buf;
    size_t m_prev_size = 0; // valid bytes in m_buf after the previous next_chunk()

    public:
    SimpleReader(const std::string& path, uint64_t start = 0) : Reader(start), m_buf(BUF_SIZE) {
        m_fd = open(path.c_str(), O_RDONLY);
        if (m_fd < 0) throw std::runtime_error("Cannot open file");

        if (lseek(m_fd, m_pos, SEEK_SET) < 0) {
            close(m_fd);
            throw std::runtime_error("SimpleReader(): lseek failed");
        }

        m_sparse.init(m_fd);
    }

    const char* name() const override {
        return "Simple";
    }

    bool next_chunk(Chunk& chunk) override {
        uint64_t pos, end;
        bool jumped;
        if (!next_data_range(pos, end, jumped))
            return false; // the rest of the file is a hole

        // keep the tail of the previous chunk, unless there is a gap after it
        size_t overlap = (!m_first && !jumped) ? std::min<size_t>(m_overlap, m_prev_size) : 0;
        m_first = false;
        if (overlap)
            std::memmove(m_buf.data(), m_buf.data() + m_prev_size - overlap, overlap);

        // pread(): the file offset is moved by SparseMap
        size_t want = (size_t)std::min<uint64_t>(BUF_SIZE - overlap, end - pos);
        ssize_t nread = pread(m_fd, m_buf.data() + overlap, want, pos);
        if (nread < 0) {
            fprintf(stderr, "read(0x%zx) at 0x%" PRIx64 ": %s\n", want, pos, strerror(errno));
            exit(1);
        }
        if (nread == 0)
            return false;

        chunk.data = m_buf.data();
        chunk.pos = pos - overlap;
        chunk.size = nread + overlap;
        m_pos = pos + nread;
        m_prev_size = chunk.size;
        return true;
    }

    ~SimpleReader() {
        close(m_fd);
    }
};

