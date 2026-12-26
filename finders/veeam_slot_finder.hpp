extern "C" {
    uint32_t vcrc32(uint32_t crc, const char *buf, unsigned int len);
}

#define CRC32_SIZE 4

class VeeamSlotFinder : public Finder {
    size_t m_block_size = 0x7f078 + CRC32_SIZE;

    public:
    VeeamSlotFinder(){
    }

    const char* name() const override {
        return "VeeamSlot";
    }

    size_t get_overlap() const override {
        return m_step >= m_block_size ? 0 : (m_block_size - 1);
    }

    void set_block_size(size_t size) override {
        if( size <= CRC32_SIZE )
            throw std::invalid_argument("VeeamSlotFinder: block size must be > CRC32_SIZE");
        m_block_size = size;
    }

    void process_chunk(const Chunk& chunk) override {
        if( m_block_size <= CRC32_SIZE )
            throw std::invalid_argument("VeeamSlotFinder: block size must be > CRC32_SIZE");

        if (chunk.size < m_block_size) return;
        char* chunk_end_ = chunk.data + chunk.size - m_block_size;

        for( char* ptr = chunk.data; ptr <= chunk_end_ && !g_stop; ptr += m_step ){
            uint32_t* p_int = (uint32_t*)ptr;
            uint32_t declared_crc = p_int[0];
            if( declared_crc == 0 )
                continue;

            uint32_t has_snapshot = p_int[1];
            if( has_snapshot != 1 )
                continue;

            uint32_t actual_crc = vcrc32(0, ptr+CRC32_SIZE, m_block_size-CRC32_SIZE);
            if( actual_crc == declared_crc ){
                found(0, chunk, ptr);
            }
        }
    }
};
