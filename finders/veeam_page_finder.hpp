#include <openssl/evp.h>
#include <openssl/err.h>

#define VEEAM_PAGE_SIZE 4096
#define MD5_DIGEST_SIZE 16

class VeeamPageFinder : public Finder {
    size_t m_block_size = VEEAM_PAGE_SIZE;

    public:
    VeeamPageFinder(){
    }

    const char* name() const override {
        return "VeeamPage";
    }

    size_t get_overlap() const override {
        return m_step >= m_block_size ? 0 : (m_block_size - 1);
    }

    void set_block_size(size_t size) override {
        if( size <= MD5_DIGEST_SIZE )
            throw std::invalid_argument("VeeamPageFinder: block size must be > MD5_DIGEST_SIZE");
        m_block_size = size;
    }

    void process_chunk(const Chunk& chunk) override {
        if( m_block_size <= MD5_DIGEST_SIZE )
            throw std::invalid_argument("VeeamPageFinder: block size must be > MD5_DIGEST_SIZE");

        if (chunk.size < m_block_size) return;
        char* chunk_end_ = chunk.data + chunk.size - m_block_size;

        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hashLen;

        // Create and initialize the context
        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        if(mdctx == NULL) handleErrors();

        for( char* ptr = chunk.data; ptr <= chunk_end_ && !g_stop; ptr += m_step ){
            if(1 != EVP_DigestInit_ex(mdctx, EVP_md5(), NULL)) handleErrors();
            if(1 != EVP_DigestUpdate(mdctx, ptr+MD5_DIGEST_SIZE, m_block_size-MD5_DIGEST_SIZE)) handleErrors();
            if(1 != EVP_DigestFinal_ex(mdctx, hash, &hashLen)) handleErrors();

            if( *(__uint128_t*)hash == *(__uint128_t*)ptr ){
                found(0, chunk, ptr);
            }
        }

        EVP_MD_CTX_free(mdctx);
    }
};
