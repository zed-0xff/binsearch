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

    public:
    SimpleReader(const std::string& path, uint64_t start = 0) : Reader(start), m_buf(BUF_SIZE) {
        m_fd = open(path.c_str(), O_RDONLY);
        if (m_fd < 0) throw std::runtime_error("Cannot open file");

        if (lseek(m_fd, m_pos, SEEK_SET) < 0) {
            close(m_fd);
            throw std::runtime_error("SimpleReader(): lseek failed");
        }
    }

    const char* name() const override {
        return "Simple";
    }

    bool next_chunk(Chunk& chunk) override {
        chunk.data = m_buf.data();
        ssize_t nread;
        if (m_first || m_overlap == 0) {
            m_first = false;
            chunk.pos = m_pos;
            nread = read(m_fd, m_buf.data(), BUF_SIZE);
            if (nread < 0){
                fprintf(stderr, "read(0x%zx): %s\n", BUF_SIZE, strerror(errno));
                exit(1);
            }
            if (nread == 0)
                return false;
            chunk.size = nread;
        } else {
            chunk.pos = m_pos - m_overlap;
            // copy the last part of the buffer to the beginning
            std::memmove(m_buf.data(), m_buf.data() + BUF_SIZE - m_overlap, m_overlap);
            // read new data into the buffer + overlap
            nread = read(m_fd, m_buf.data() + m_overlap, BUF_SIZE - m_overlap);
            if (nread < 0){
                fprintf(stderr, "read(0x%" PRIx64 "): %s\n", BUF_SIZE - m_overlap, strerror(errno));
                exit(1);
            }
            if (nread == 0)
                return false;
            chunk.size = nread + m_overlap;
        }
        m_pos += nread;

        return true;
    }

    ~SimpleReader() {
        close(m_fd);
    }
};

