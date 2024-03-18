#include "finder.hpp"
#include "lookup.h"

class Little2HashFinder : public Finder {
    std::vector<uint64_t> m_patterns;
    size_t m_block_size = 1;

    public:
    Little2HashFinder(std::vector<std::string> patterns){
        m_patterns.reserve(patterns.size());

        for( const std::string pattern : patterns ){
            if( pattern.size() != 8 ){
                throw std::runtime_error("Little2HashFinder: pattern size must be 8 bytes");
            }
            m_patterns.push_back(*(uint64_t*)pattern.c_str());
        }
    }

    void set_block_size(size_t size) override {
        m_block_size = size;
    }

    void process(void* mem_start, size_t mem_size) override {
        if( m_block_size == 0 )
            throw std::invalid_argument("Little2HashFinder: block size must be > 0");

        char* mem_end = (char*)mem_start + mem_size - m_block_size;
        start(mem_start, m_patterns.size());

        uint32_t hash2[2];
        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();

            for( int i=0; i<m_patterns.size(); i++ ){
                *(uint64_t*)hash2= 0;
                hashlittle2(m_ptr, m_block_size, &hash2[0], &hash2[1]);

                if( *(uint64_t*)hash2 == m_patterns[i] ){
                    found(i);
                }
            }
        }
        finish();
    }
};
