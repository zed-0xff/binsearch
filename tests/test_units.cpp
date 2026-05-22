#include <gtest/gtest.h>
#include "units.hpp"

// bytes2human

TEST(Bytes2Human, Zero)      { EXPECT_EQ(bytes2human(0), "0"); }
TEST(Bytes2Human, SmallValue){ EXPECT_EQ(bytes2human(512), "512"); }
TEST(Bytes2Human, Kilobytes) { EXPECT_EQ(bytes2human(5ULL * 1024), "5kb"); }
TEST(Bytes2Human, Megabytes) { EXPECT_EQ(bytes2human(5ULL * 1024 * 1024), "5mb"); }
TEST(Bytes2Human, Gigabytes) { EXPECT_EQ(bytes2human(5ULL * 1024 * 1024 * 1024), "5gb"); }
TEST(Bytes2Human, Terabytes) { EXPECT_EQ(bytes2human(5ULL * 1024 * 1024 * 1024 * 1024), "5tb"); }

// human2bytes

TEST(Human2Bytes, PlainNumber)    { EXPECT_EQ(human2bytes("1024"), 1024ULL); }
TEST(Human2Bytes, KB)             { EXPECT_EQ(human2bytes("4kb"), 4096ULL); }
TEST(Human2Bytes, MB)             { EXPECT_EQ(human2bytes("1mb"), 1024ULL * 1024); }
TEST(Human2Bytes, GB)             { EXPECT_EQ(human2bytes("1gb"), 1024ULL * 1024 * 1024); }
TEST(Human2Bytes, TB)             { EXPECT_EQ(human2bytes("1tb"), 1024ULL * 1024 * 1024 * 1024); }
TEST(Human2Bytes, UppercaseUnit)  { EXPECT_EQ(human2bytes("1KB"), 1024ULL); }
TEST(Human2Bytes, HexLower)       { EXPECT_EQ(human2bytes("0xff"), 255ULL); }
TEST(Human2Bytes, HexUpper)       { EXPECT_EQ(human2bytes("0xFF"), 255ULL); }
TEST(Human2Bytes, HexCapX)        { EXPECT_EQ(human2bytes("0X1000"), 0x1000ULL); }
TEST(Human2Bytes, Overflow)       { EXPECT_THROW(human2bytes("99999999tb"), std::runtime_error); }
TEST(Human2Bytes, BadUnit)        { EXPECT_THROW(human2bytes("5zb"), std::runtime_error); }

// seconds2human

TEST(Seconds2Human, Zero)           { EXPECT_EQ(seconds2human(0), "0s"); }
TEST(Seconds2Human, Seconds)        { EXPECT_EQ(seconds2human(45), "45s"); }
TEST(Seconds2Human, ExactMinute)    { EXPECT_EQ(seconds2human(60), "1m0s"); }
TEST(Seconds2Human, MinutesSeconds) { EXPECT_EQ(seconds2human(90), "1m30s"); }
TEST(Seconds2Human, HoursMinutes)   { EXPECT_EQ(seconds2human(3661), "1h1m"); }
TEST(Seconds2Human, Days)           { EXPECT_EQ(seconds2human(86400), "1d0h"); }
TEST(Seconds2Human, MaxUnits1)      { EXPECT_EQ(seconds2human(3661, 1), "1h"); }
TEST(Seconds2Human, MaxUnits3)      { EXPECT_EQ(seconds2human(3661, 3), "1h1m1s"); }
