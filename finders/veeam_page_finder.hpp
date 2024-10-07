#include <openssl/evp.h>
#include <openssl/err.h>

#define VEEAM_PAGE_SIZE 4096
#define MD5_DIGEST_SIZE 16

class VeeamPageFinder : public Finder {
    size_t m_block_size = VEEAM_PAGE_SIZE;

    public:
    VeeamPageFinder(){
    }

    void set_block_size(size_t size) override {
        if( size <= MD5_DIGEST_SIZE )
            throw std::invalid_argument("VeeamPageFinder: block size must be > MD5_DIGEST_SIZE");
        m_block_size = size;
    }

    void process(void* mem_start, size_t mem_size) override {
        if( m_block_size <= MD5_DIGEST_SIZE )
            throw std::invalid_argument("VeeamPageFinder: block size must be > MD5_DIGEST_SIZE");

        char* mem_end = (char*)mem_start + mem_size - m_block_size;
        start(mem_start, mem_size, 1); // fake npatterns count for start() to prevent 'no patterns' exception

        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hashLen;

        // Create and initialize the context
        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        if(mdctx == NULL) handleErrors();

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();

            if(1 != EVP_DigestInit_ex(mdctx, EVP_md5(), NULL)) handleErrors();
            if(1 != EVP_DigestUpdate(mdctx, m_ptr+MD5_DIGEST_SIZE, m_block_size-MD5_DIGEST_SIZE)) handleErrors();
            if(1 != EVP_DigestFinal_ex(mdctx, hash, &hashLen)) handleErrors();

            if( *(__uint128_t*)hash == *(__uint128_t*)m_ptr ){
                found(0);
            }
        }
        finish();
    }
};
