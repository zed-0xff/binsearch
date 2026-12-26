#include "../hash/lookup.h"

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

    const char* name() const override {
        return "Little2";
    }

    size_t get_overlap() const override {
        return m_step >= (m_block_size + 8) ? 0 : (m_block_size + 8 - 1);
    }

    void set_block_size(size_t size) override {
        m_block_size = size;
    }

    void process_chunk(const Chunk& chunk) override {
        if( m_block_size == 0 )
            throw std::invalid_argument("Little2HashFinder: block size must be > 0");

        if (chunk.size < m_block_size) return;
        char* chunk_end_ = chunk.data + chunk.size - m_block_size;

        uint32_t hash2[2];
        for( char* ptr = chunk.data; ptr <= chunk_end_ && !g_stop; ptr += m_step ){
            for( int i=0; i<m_patterns.size(); i++ ){
                *(uint64_t*)hash2= 0;
                hashlittle2(ptr, m_block_size, &hash2[0], &hash2[1]);

                if( *(uint64_t*)hash2 == m_patterns[i] ){
                    found(i, chunk, ptr);
                }
            }
        }
    }
};
