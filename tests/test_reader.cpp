#include <gtest/gtest.h>

#include <cstdlib>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "units.hpp"
#include "readers/reader.hpp"

namespace {

const uint64_t MB = 1024 * 1024;

// "A" x 1MB, a hole, "B" x 1MB at 64MB, then a hole to EOF (total size: 96MB)
class SparseFile : public ::testing::Test {
protected:
    std::string path;
    uint64_t size = 96 * MB;
    bool is_sparse = false;

    void SetUp() override {
        const char* tmp = getenv("TMPDIR");
        path = std::string(tmp ? tmp : "/tmp") + "/binsearch_reader_test_XXXXXX";
        int fd = mkstemp(&path[0]);
        ASSERT_GE(fd, 0);

        std::string a(MB, 'A'), b(MB, 'B');
        ASSERT_EQ((ssize_t)MB, pwrite(fd, a.data(), MB, 0));
        ASSERT_EQ((ssize_t)MB, pwrite(fd, b.data(), MB, 64 * MB));
        ASSERT_EQ(0, ftruncate(fd, size));

        // some filesystems have no sparse files, then there is nothing to skip
        struct stat st;
        ASSERT_EQ(0, fstat(fd, &st));
        is_sparse = (uint64_t)st.st_blocks * 512 < size / 2;
        close(fd);
    }

    void TearDown() override {
        unlink(path.c_str());
    }

    char expected(uint64_t pos) const {
        if (pos < MB) return 'A';
        if (pos >= 64 * MB && pos < 65 * MB) return 'B';
        return 0;
    }

    // reads the whole file, checks the content of every chunk, returns the number of bytes delivered
    uint64_t read_all(Reader& reader, uint64_t* covered_data = nullptr) {
        uint64_t total = 0, data = 0, prev_end = 0;
        Chunk chunk;
        while (reader.next_chunk(chunk)) {
            EXPECT_GT(chunk.size, 0u);
            EXPECT_GE(chunk.pos, prev_end > 0 ? prev_end - 16 : 0); // never goes back by more than overlap
            for (size_t i = 0; i < chunk.size; i++) {
                if (chunk.data[i] != expected(chunk.pos + i)) {
                    ADD_FAILURE() << "wrong data at " << chunk.pos + i;
                    return total;
                }
                if (chunk.data[i]) data++;
            }
            total += chunk.size;
            prev_end = chunk.pos + chunk.size;
        }
        if (covered_data) *covered_data = data;
        return total;
    }
};

} // namespace

TEST_F(SparseFile, MMapSkipsHoles) {
    auto reader = Reader::create(path, 0);
    ASSERT_STREQ(reader->name(), "MMap");
    uint64_t data = 0;
    uint64_t total = read_all(*reader, &data);
    EXPECT_EQ(data, 2 * MB);
    if (is_sparse) EXPECT_LT(total, 4 * MB);
}

TEST_F(SparseFile, SimpleSkipsHoles) {
    // an unaligned start offset can't be mmapped
    auto reader = Reader::create(path, 1);
    ASSERT_STREQ(reader->name(), "Simple");
    uint64_t data = 0;
    uint64_t total = read_all(*reader, &data);
    EXPECT_EQ(data, 2 * MB - 1);
    if (is_sparse) EXPECT_LT(total, 4 * MB);
}

TEST_F(SparseFile, SimpleSkipsHolesWithOverlap) {
    auto reader = Reader::create(path, 1);
    reader->set_overlap(7);
    uint64_t data = 0;
    uint64_t total = read_all(*reader, &data);
    EXPECT_GE(data, 2 * MB - 1);
    if (is_sparse) EXPECT_LT(total, 4 * MB);
}

TEST_F(SparseFile, StridePhaseIsKeptAfterHole) {
    auto reader = Reader::create(path, 0);
    reader->set_stride(4099); // doesn't divide the offset of the second data region
    Chunk chunk;
    uint64_t second = 0;
    while (reader->next_chunk(chunk)) {
        if (chunk.pos >= 64 * MB && !second) second = chunk.pos;
    }
    if (is_sparse) {
        ASSERT_NE(second, 0u);
        EXPECT_EQ(second % 4099, 0u);
        EXPECT_LT(second, 64 * MB + 4099);
    }
}
