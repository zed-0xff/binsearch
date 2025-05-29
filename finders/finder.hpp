#pragma once
#include "../units.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

#include <sys/mman.h>
#include <string.h> // memcmp

#define GC_SIZE_X2 1024*1024*1024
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

    virtual void set_block_size(size_t size){
        throw std::invalid_argument("unsupported by this finder");
    }

    void set_step(size_t step){
        if( step == 0 ) throw std::invalid_argument("step must be positive");
        m_step = step;
    }

    void set_start(size_t offset){
        m_add = offset;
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

    virtual void process(void* start, size_t size) = 0;

    protected:
    static bool g_stop;
    struct timespec m_start_time, m_prev_time;
    size_t m_nfound = 0, m_step = 1, m_add = 0, m_shift = 0;
    char *m_start, *m_end, *m_ptr, *m_gc;
    int m_verbosity = 0;
    FILE* m_offsets_file = nullptr;
    int m_hexdump_width = DEFAULT_HEXDUMP_WIDTH;
    bool m_need_flush = false;

    void start(void* mem_start, size_t size, size_t npatterns){
        if( npatterns == 0 ) throw std::invalid_argument("no patterns");
        if( m_step == 0 ) throw std::invalid_argument("step must be positive");

        g_stop = false;
        m_start = m_gc = (char*)mem_start;
        m_end = m_start + size;
        clock_gettime(CLOCK_MONOTONIC, &m_start_time); // Start timing
        m_prev_time = m_start_time;
    }

    inline void step(){
        static int c = 0;
        if( ++c < 100 ) return;
        c = 0;

        struct timespec cur_time;
        clock_gettime(CLOCK_MONOTONIC, &cur_time);
        uint64_t dt = (cur_time.tv_sec - m_prev_time.tv_sec) * 1000000000L + (cur_time.tv_nsec - m_prev_time.tv_nsec);
        if( dt > 100000000 ){
            show_progress();
            if( m_need_flush ){
                m_need_flush = false;
                fflush(m_offsets_file);
            }
        }
    }

    void show_progress(){
        try_gc();
        if( m_verbosity < -1 )
            return;

        clock_gettime(CLOCK_MONOTONIC, &m_prev_time);
        uint64_t dt = (m_prev_time.tv_sec - m_start_time.tv_sec) * 1000000000L + (m_prev_time.tv_nsec - m_start_time.tv_nsec);
        dt /= 1000000000; // elapsed time in seconds
        if( dt == 0 ) dt = 1;

        uint64_t offset = m_ptr - m_start;
        std::string eta;
        if(dt > 0) { // Ensure dt is not 0 to avoid division by zero
            uint64_t remaining_work = m_end - m_ptr; // Calculate remaining work
            uint64_t speed_of_progress = offset / dt; // This is already calculated
            if(speed_of_progress > 0) { // Ensure speed is not 0 to avoid division by zero
                uint64_t remaining_time = remaining_work / speed_of_progress; // Calculate remaining time
                eta = seconds2human(remaining_time, 1);
            } else {
                eta = "?";
            }
        } else {
            eta = "?"; // If elapsed time is 0, can't calculate ETA
        }

        printf("[%%] %s/%s = %ldmb/s, eta: %s, found: %ld ..     \r",
            bytes2human(offset).c_str(),
            seconds2human(dt).c_str(),
            offset/dt/1024/1024,
            eta.c_str(),
            m_nfound
            );

        fflush(stdout);
    }

    void try_gc(){
        if( m_ptr - m_gc > GC_SIZE_X2 ){
            //madvise(m_gc, GC_SIZE_X2/2, MADV_DONTNEED);
            munmap(m_gc, GC_SIZE_X2/2);
            m_gc += GC_SIZE_X2/2;
        }
    }

    void found(int idx){
        m_nfound++;
        uint64_t offset = m_ptr - m_start + m_add;

        if( m_offsets_file ){
            fwrite(&offset, sizeof(offset), 1, m_offsets_file);
            m_need_flush = true;
        }

        if( m_verbosity < 0 )
            return;

        //printf("%12lx: %*d                             \n", m_ptr - m_start + m_add, idx+1, idx+1);
        printf("%12lx:", offset);
        for( int i=0; i<m_hexdump_width; i++ ){
            printf(" %02x", (unsigned char)m_ptr[i]);
        }
        puts("");
    }

    void finish(){
        printf("[=] Done. Found: %ld                              \n", m_nfound);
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

    void process(void* mem_start, size_t mem_size) override {
        char* mem_end = (char*)mem_start + mem_size - sizeof(uint32_t);
        start(mem_start, mem_size, m_patterns.size());

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();
            for( int i=0; i<m_patterns.size(); i++ ){
                if( *(uint32_t*)(m_ptr+m_shift) == m_patterns[i] ){
                    found(i);
                }
            }
        }
        finish();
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

    void process(void* mem_start, size_t mem_size) override {
        char* mem_end = (char*)mem_start + mem_size - sizeof(uint64_t);
        start(mem_start, mem_size, m_patterns.size());

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();
            for( int i=0; i<m_patterns.size(); i++ ){
                if( *(uint64_t*)(m_ptr+m_shift) == m_patterns[i] ){
                    found(i);
                }
            }
        }
        finish();
    }
};

// slowest one
class StringFinder : public Finder {
    std::vector<std::string> m_patterns;

    public:
    StringFinder(std::vector<std::string> patterns) : m_patterns(patterns) {
    }

    void process(void* mem_start, size_t mem_size) override {
        char* mem_end = (char*)mem_start + mem_size;
        start(mem_start, mem_size, m_patterns.size());

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();

            for( int i=0; i<m_patterns.size(); i++ ){
                const std::string& pattern = m_patterns[i];
                if( mem_end-m_ptr < pattern.size() ) continue;

                if( memcmp(m_ptr + m_shift, &pattern[0], pattern.size()) == 0 ){
                    found(i);
                }
            }
        }
        finish();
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
