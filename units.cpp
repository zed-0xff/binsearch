#include "units.hpp"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <vector>

std::string bytes2human(uint64_t size){
    static const std::vector<std::string> units { "", "kb", "mb", "gb", "tb" };

    if( size == 0 )
        return "0";

    int i = 0;
    while( i<units.size() && size > 4096 ){
        i++;
        size/=1024;
    }
    return std::to_string(size) + units[i];
}

uint64_t human2bytes(const std::string& size) {
    static const std::map<std::string, uint64_t> units = {
        {"kb", 1024},
        {"mb", 1024 * 1024},
        {"gb", 1024 * 1024 * 1024},
        {"tb", 1024ULL * 1024 * 1024 * 1024}
    };

    // if size starts with "0x" then it's a hex number
    if (size.length() > 2 && size[0] == '0' && (size[1]|0x20) == 'x') {
        return std::stoull(size, nullptr, 16);
    }

    size_t i = 0;
    for (; i < size.length(); ++i) {
        if (!isdigit(size[i])) {
            break;
        }
    }

    std::string numberPart = size.substr(0, i);
    std::string unitPart = i < size.length() ? size.substr(i) : "";
    std::transform(unitPart.begin(), unitPart.end(), unitPart.begin(), ::tolower);

    uint64_t number = std::stoull(numberPart);

    if( unitPart.size() == 1 )
        unitPart += 'b';

    if (!unitPart.empty() && units.find(unitPart) == units.end()) {
        throw std::runtime_error("Unsupported unit: " + unitPart);
    }

    uint64_t multiplier = unitPart.empty() ? 1 : units.at(unitPart);
    uint64_t result = number * multiplier;

    // Simple overflow check, not comprehensive
    if (multiplier != 1 && result / multiplier != number) {
        throw std::runtime_error("Resulting value out of range.");
    }

    return result;
}
