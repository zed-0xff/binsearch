#pragma once
#include "../chunk.hpp"
#include "../units.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

#include <string.h> // memcmp
#include <inttypes.h> // PRIu64

#define DEFAULT_HEXDUMP_WIDTH 32

class Finder {
    public:
    virtual ~Finder() = default; // Virtual destructor

    static Finder* create(const std::vector<std::string> patterns);
    static Finder* create_bin(const std::vector<std::string> patterns);
    static std::string hex2bin(const std::string& hex);
    static void stop(){
        g_stop = true;
    }

    virtual void finish(){
        printf("[=] Done. Found: %ld                              \n", m_nfound);
    }

    virtual size_t get_overlap() const = 0;
    virtual const char* name() const = 0;

    virtual void set_block_size(size_t size){
        throw std::invalid_argument("unsupported by this finder");
    }

    void set_step(size_t step){
        if( step == 0 ) throw std::invalid_argument("step must be positive");
        m_step = step;
    }

    void set_start_pos(size_t offset){
        m_start_pos = offset;
    }

    void set_total_size(size_t size){
        m_total_size = size;
    }

    void set_shift(size_t offset){
        m_shift = offset;
    }

    void set_verbosity(int v){
        m_verbosity = v;
    }

    void set_offsets_file(FILE* f){
        m_offsets_file = f;
    }

    void set_hexdump_width(int w){
        m_hexdump_width = w;
    }

    virtual void start(){
        g_stop = false;
        clock_gettime(CLOCK_MONOTONIC, &m_start_time); // Start timing
        m_prev_time = m_start_time;
    }

    virtual void process_chunk(const Chunk& chunk) = 0;

    void update_progress(size_t chunk_pos) {
        struct timespec cur_time;
        clock_gettime(CLOCK_MONOTONIC, &cur_time);
        uint64_t dt = (cur_time.tv_sec - m_prev_time.tv_sec) * 1000000000L + (cur_time.tv_nsec - m_prev_time.tv_nsec);
        if( dt < 100000000 )
            return;

        if( m_need_flush ){
            m_need_flush = false;
            fflush(m_offsets_file);
        }

        if( m_verbosity < -1 )
            return;

        m_prev_time = cur_time;
        dt = (m_prev_time.tv_sec - m_start_time.tv_sec) * 1000000000L + (m_prev_time.tv_nsec - m_start_time.tv_nsec);
        dt /= 1000000000; // elapsed time in seconds
        if( dt == 0 ) dt = 1;

        size_t bytes_done = chunk_pos - m_start_pos;
        std::string eta;
        if(dt > 0) { // Ensure dt is not 0 to avoid division by zero
            uint64_t remaining_work = m_total_size - bytes_done; // Calculate remaining work
            uint64_t speed_of_progress = bytes_done / dt; // This is already calculated
            if(speed_of_progress > 0) { // Ensure speed is not 0 to avoid division by zero
                uint64_t remaining_time = remaining_work / speed_of_progress; // Calculate remaining time
                eta = seconds2human(remaining_time, 1);
            } else {
                eta = "?";
            }
        } else {
            eta = "?"; // If elapsed time is 0, can't calculate ETA
        }

        printf("[%%] %s/%s = %" PRIu64 "mb/s, eta: %s, found: %ld ..     \r",
            bytes2human(bytes_done).c_str(),
            seconds2human(dt).c_str(),
            bytes_done/dt/1024/1024,
            eta.c_str(),
            m_nfound
            );

        fflush(stdout);
    }

    protected:
    static bool g_stop;
    struct timespec m_start_time, m_prev_time;
    size_t m_nfound = 0, m_step= 1, m_shift = 0, m_total_size = 0, m_start_pos = 0;
    int m_verbosity = 0;
    FILE* m_offsets_file = nullptr;
    int m_hexdump_width = DEFAULT_HEXDUMP_WIDTH;
    bool m_need_flush = false;

//    void start(size_t start_pos, size_t size, size_t npatterns){
//        if( npatterns == 0 ) throw std::invalid_argument("no patterns");
//        if( m_step == 0 ) throw std::invalid_argument("step must be positive");
//
//        g_stop = false;
//        clock_gettime(CLOCK_MONOTONIC, &m_start_time); // Start timing
//        m_prev_time = m_start_time;
//        m_start_pos = start_pos;
//    }

    void found(int idx, const Chunk& chunk, const char* ptr){
        m_nfound++;

        size_t offset = chunk.pos + (ptr - chunk.data);
        if( m_offsets_file ){
            fwrite(&offset, sizeof(offset), 1, m_offsets_file);
            m_need_flush = true;
        }

        if( m_verbosity < 0 )
            return;

        printf("%12lx:", offset);
        for( int i=0; i<m_hexdump_width; i++ ){
            if (ptr + i >= chunk.data + chunk.size)
                break;
            printf(" %02x", (unsigned char)ptr[i]);
        }
        puts("");
    }
};

bool Finder::g_stop;

class DWordFinder : public Finder {
    std::vector<uint32_t> m_patterns;

    public:
    DWordFinder(std::vector<std::string> patterns){
        m_patterns.resize(patterns.size());

        std::transform(patterns.begin(), patterns.end(), m_patterns.begin(),
            [](const std::string& s) -> uint32_t { return *(uint32_t*)s.c_str(); } 
        );
    }

    const char* name() const override {
        return "DWord";
    }

    size_t get_overlap() const override {
        // m_step = 1  =>  3
        // m_step = 2  =>  2
        // m_step = 3  =>  3 
        // m_step = 4  =>  0
        // m_step = 5  =>  0
        // ...
        switch (m_step) {
            case 1: return 3;
            case 2: return 2;
            case 3: return 3;
            default: return 0;
        }
    }

    void process_chunk(const Chunk& chunk) override {
        char* chunk_end_ = chunk.data + chunk.size - sizeof(uint32_t);

        for( char* ptr = chunk.data; ptr < chunk_end_ && !g_stop; ptr += m_step ){
            for( int i=0; i<m_patterns.size(); i++ ){
                if( *(uint32_t*)(ptr+m_shift) == m_patterns[i] ){
                    found(i, chunk, ptr);
                }
            }
        }
    }
};

class QWordFinder : public Finder {
    std::vector<uint64_t> m_patterns;

    public:
    QWordFinder(std::vector<std::string> patterns){
        m_patterns.resize(patterns.size());

        std::transform(patterns.begin(), patterns.end(), m_patterns.begin(),
            [](const std::string& s) -> uint64_t { return *(uint64_t*)s.c_str(); } 
        );
    }

    const char* name() const override {
        return "QWord";
    }

    size_t get_overlap() const override {
        switch (m_step) {
            case 1: return 7;
            case 2: return 6;
            case 3: return 7;
            case 4: return 4;
            case 5: return 7;
            case 6: return 4;
            case 7: return 7;
            default: return 0;
        }
    }

    void process_chunk(const Chunk& chunk) override {
        char* chunk_end_ = chunk.data + chunk.size - sizeof(uint64_t);

        for( char* ptr = chunk.data; ptr < chunk_end_ && !g_stop; ptr += m_step ){
            for( int i=0; i<m_patterns.size(); i++ ){
                if( *(uint64_t*)(ptr+m_shift) == m_patterns[i] ){
                    found(i, chunk, ptr);
                }
            }
        }
    }
};

// slowest one
class StringFinder : public Finder {
    std::vector<std::string> m_patterns;

    public:
    StringFinder(std::vector<std::string> patterns) : m_patterns(patterns) {
    }

    const char* name() const override {
        return "String";
    }

    size_t get_overlap() const override {
        size_t max_len = 0;
        for (const auto& pattern : m_patterns) {
            if (pattern.size() > max_len) {
                max_len = pattern.size();
            }
        }
        return max_len - 1;
    }

    void process_chunk(const Chunk& chunk) override {
        char* chunk_end_ = chunk.data + chunk.size;

        for( char* ptr = chunk.data; ptr < chunk_end_ && !g_stop; ptr += m_step ){
            for( int i=0; i<m_patterns.size(); i++ ){
                const std::string& pattern = m_patterns[i];
                if( ptr + m_shift + pattern.size() > chunk_end_ ) continue;

                if( memcmp(ptr + m_shift, pattern.data(), pattern.size()) == 0 ){
                    found(i, chunk, ptr);
                }
            }
        }
    }
};

// patterns are hex strings
Finder* Finder::create(const std::vector<std::string> patterns){
    std::vector<std::string> bin_patterns;
    std::transform(patterns.begin(), patterns.end(), std::back_inserter(bin_patterns), hex2bin);

    return create_bin(bin_patterns);
}

// patterns are binary strings
Finder* Finder::create_bin(const std::vector<std::string> patterns){
    if (std::all_of(patterns.begin(), patterns.end(), [](const std::string& pattern) { return pattern.length() == 8; })) {
        return new QWordFinder(patterns);
    }
    if( std::all_of(patterns.begin(), patterns.end(), [](const std::string& pattern) { return pattern.length() == 4; }) ){
        return new DWordFinder(patterns);
    }
    return new StringFinder(patterns);
}

// converts ASCII string with hexadecimal numbers to binary string
std::string Finder::hex2bin(const std::string& hex) {
    std::string output;
    std::string::const_iterator it = hex.begin();

    while (it != hex.end()) {
        // Skip any spaces
        if (std::isspace(*it)) {
            ++it;
            continue;
        }

        // Assuming the hex string is well-formed and has an even length
        int value = 0;
        std::istringstream hex_byte(std::string(it, it + 2));
        if (hex_byte >> std::hex >> value) {
            output += static_cast<char>(value);
            it += 2; // Move past the two hex characters
        } else {
            fprintf(stderr, "[!] invalid hex format: %s\n", std::string(it, hex.end()).c_str());
            exit(1);
        }
    }

    return output;
}
