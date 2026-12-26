#include <gtest/gtest.h>
#include <memory>

#include "finders/finder.hpp"
#include "finders/zero_finder.hpp"

// hex2bin

TEST(Hex2Bin, BasicBytes) {
    EXPECT_EQ(Finder::hex2bin("deadbeef"), std::string("\xde\xad\xbe\xef", 4));
}

TEST(Hex2Bin, UpperCase) {
    EXPECT_EQ(Finder::hex2bin("DEADBEEF"), std::string("\xde\xad\xbe\xef", 4));
}

TEST(Hex2Bin, WithSpaces) {
    EXPECT_EQ(Finder::hex2bin("01 02 03"), std::string("\x01\x02\x03", 3));
}

TEST(Hex2Bin, Empty) {
    EXPECT_EQ(Finder::hex2bin(""), std::string(""));
}

// Underflow guard: chunk smaller than pattern must not crash or read OOB

TEST(DWordFinder, SmallChunkNocrash) {
    auto finder = std::unique_ptr<Finder>(
        Finder::create_bin({std::string("\x01\x02\x03\x04", 4)}, 1, 0));
    finder->set_total_size(10);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[2] = {0x01, 0x02};
    Chunk chunk(0, 2, buf);
    EXPECT_NO_THROW(finder->process_chunk(chunk));
    EXPECT_EQ(finder->get_nfound(), 0u);
}

TEST(QWordFinder, SmallChunkNocrash) {
    auto finder = std::unique_ptr<Finder>(
        Finder::create_bin({std::string("\x01\x02\x03\x04\x05\x06\x07\x08", 8)}, 1, 0));
    finder->set_total_size(10);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[3] = {0x01, 0x02, 0x03};
    Chunk chunk(0, 3, buf);
    EXPECT_NO_THROW(finder->process_chunk(chunk));
    EXPECT_EQ(finder->get_nfound(), 0u);
}

// Pattern matching

TEST(DWordFinder, FindsPattern) {
    std::string pattern("\xde\xad\xbe\xef", 4);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(10);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, '\xde', '\xad', '\xbe', '\xef', 0x00};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 1u);
}

TEST(DWordFinder, FindsMultiple) {
    std::string pattern("\xaa\xbb\xcc\xdd", 4);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(20);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    // trailing byte ensures second match at offset 5 is within chunk_end_ = buf+size-4
    char buf[] = {'\xaa', '\xbb', '\xcc', '\xdd',
                  0x00,
                  '\xaa', '\xbb', '\xcc', '\xdd', 0x00};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 2u);
}

TEST(QWordFinder, FindsPattern) {
    std::string pattern("\x01\x02\x03\x04\x05\x06\x07\x08", 8);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(20);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, '\x01', '\x02', '\x03', '\x04', '\x05', '\x06', '\x07', '\x08', 0x00};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 1u);
}

TEST(DWordFinder, NoFalsePositive) {
    std::string pattern("\xde\xad\xbe\xef", 4);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(10);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 0u);
}

// ZeroFinder: verify is_zeroes handles size < ZERO_CHUNK_SIZE correctly (no infinite loop)

TEST(ZeroFinder, SmallAllZeroChunk) {
    ZeroFinder finder(4);
    finder.set_total_size(4);
    finder.set_start_pos(0);
    finder.set_verbosity(-2);

    testing::internal::CaptureStdout();
    finder.start();

    char buf[4] = {0, 0, 0, 0};
    Chunk chunk(0, 4, buf);
    EXPECT_NO_THROW(finder.process_chunk(chunk));
    testing::internal::GetCapturedStdout();
}

TEST(ZeroFinder, SmallMixedChunk) {
    ZeroFinder finder(4);
    finder.set_total_size(4);
    finder.set_start_pos(0);
    finder.set_verbosity(-2);

    testing::internal::CaptureStdout();
    finder.start();

    char buf[4] = {0, 1, 0, 0};
    Chunk chunk(0, 4, buf);
    EXPECT_NO_THROW(finder.process_chunk(chunk));
    testing::internal::GetCapturedStdout();
}

// A match that ends exactly at the end of the chunk must be found

TEST(DWordFinder, FindsPatternAtChunkEnd) {
    std::string pattern("\xde\xad\xbe\xef", 4);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(8);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, 0x00, '\xde', '\xad', '\xbe', '\xef'};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 1u);
}

TEST(QWordFinder, FindsPatternAtChunkEnd) {
    std::string pattern("\x01\x02\x03\x04\x05\x06\x07\x08", 8);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 0));
    finder->set_total_size(8);
    finder->set_start_pos(0);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, '\x01', '\x02', '\x03', '\x04', '\x05', '\x06', '\x07', '\x08'};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 1u);
}

TEST(DWordFinder, ChunkEndWithShiftNoOverread) {
    std::string pattern("\xde\xad\xbe\xef", 4);
    auto finder = std::unique_ptr<Finder>(Finder::create_bin({pattern}, 1, 2));
    finder->set_total_size(8);
    finder->set_start_pos(0);
    finder->set_shift(2);
    finder->set_verbosity(-2);
    finder->start();

    char buf[] = {0x00, 0x00, '\xde', '\xad', '\xbe', '\xef'};
    Chunk chunk(0, sizeof(buf), buf);
    finder->process_chunk(chunk);
    EXPECT_EQ(finder->get_nfound(), 1u);
}
