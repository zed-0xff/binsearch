#include <openssl/evp.h>
#include <openssl/err.h>

void handleErrors(void) {
    ERR_print_errors_fp(stderr);
    abort();
}

class MD5HashFinder : public Finder {
    std::vector<__uint128_t> m_patterns;
    size_t m_block_size = 0;

    public:
    MD5HashFinder(std::vector<std::string> patterns){
        m_patterns.reserve(patterns.size());

        for( const std::string pattern : patterns ){
            if( pattern.size() != 16 ){
                throw std::runtime_error("MD5HashFinder: pattern size must be 16 bytes");
            }
            m_patterns.push_back(*(__uint128_t*)pattern.c_str());
        }
    }

    const char* name() const override {
        return "MD5";
    }

    size_t get_overlap() const override {
        return m_step >= m_block_size ? 0 : (m_block_size - 1);
    }

    void set_block_size(size_t size) override {
        m_block_size = size;
    }

    void process_chunk(const Chunk& chunk) override {
        if( m_block_size == 0 )
            throw std::invalid_argument("MD5HashFinder: block size must be > 0");

        if (chunk.size < m_block_size) return;
        char* chunk_end_ = chunk.data + chunk.size - m_block_size;

        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hashLen;

        // Create and initialize the context
        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        if(mdctx == NULL) handleErrors();

        for( char* ptr = chunk.data; ptr <= chunk_end_ && !g_stop; ptr += m_step ){
            for( int i=0; i<m_patterns.size(); i++ ){
                if(1 != EVP_DigestInit_ex(mdctx, EVP_md5(), NULL)) handleErrors();
                if(1 != EVP_DigestUpdate(mdctx, ptr, m_block_size)) handleErrors();
                if(1 != EVP_DigestFinal_ex(mdctx, hash, &hashLen)) handleErrors();

                if( *(__uint128_t*)hash == m_patterns[i] ){
                    found(i, chunk, ptr);
                }
            }
        }

        EVP_MD_CTX_free(mdctx);
    }
};
