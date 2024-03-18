#include "finder.hpp"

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

    void set_block_size(size_t size) override {
        m_block_size = size;
    }

    void process(void* mem_start, size_t mem_size) override {
        if( m_block_size == 0 )
            throw std::invalid_argument("MD5HashFinder: block size must be > 0");

        char* mem_end = (char*)mem_start + mem_size - m_block_size;
        start(mem_start, m_patterns.size());

        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hashLen;

        // Create and initialize the context
        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        if(mdctx == NULL) handleErrors();

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();

            for( int i=0; i<m_patterns.size(); i++ ){
                if(1 != EVP_DigestInit_ex(mdctx, EVP_md5(), NULL)) handleErrors();
                if(1 != EVP_DigestUpdate(mdctx, m_ptr, m_block_size)) handleErrors();
                if(1 != EVP_DigestFinal_ex(mdctx, hash, &hashLen)) handleErrors();

                if( *(__uint128_t*)hash == m_patterns[i] ){
                    found(i);
                }
            }
        }
        finish();
    }
};
