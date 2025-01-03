extern "C" {
    uint32_t vcrc32(uint32_t crc, const char *buf, unsigned int len);
}

#define CRC32_SIZE 4

class VeeamSlotFinder : public Finder {
    size_t m_block_size = 0x7f078 + CRC32_SIZE;

    public:
    VeeamSlotFinder(){
    }

    void set_block_size(size_t size) override {
        if( size <= CRC32_SIZE )
            throw std::invalid_argument("VeeamSlotFinder: block size must be > CRC32_SIZE");
        m_block_size = size;
    }

    void process(void* mem_start, size_t mem_size) override {
        if( m_block_size <= CRC32_SIZE )
            throw std::invalid_argument("VeeamSlotFinder: block size must be > CRC32_SIZE");

        char* mem_end = (char*)mem_start + mem_size - m_block_size;
        start(mem_start, mem_size, 1); // fake npatterns count for start() to prevent 'no patterns' exception

        for( m_ptr = (char*)mem_start; m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step();

            uint32_t* p_int = (uint32_t*)m_ptr;
            uint32_t declared_crc = p_int[0];
            if( declared_crc == 0 )
                continue;

            uint32_t has_snapshot = p_int[1];
            if( has_snapshot != 1 )
                continue;

            uint32_t actual_crc = vcrc32(0, m_ptr+CRC32_SIZE, m_block_size-CRC32_SIZE);
            if( actual_crc == declared_crc ){
                found(0);
            }
        }
        finish();
    }
};
