#include <cstdint>
#include <string>

std::string bytes2human(uint64_t size);
uint64_t human2bytes(const std::string& size);

std::string seconds2human(uint64_t seconds, size_t maxUnits = 2);
