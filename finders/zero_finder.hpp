
#define ZERO_CHUNK_SIZE 4*1024*1024UL

class ZeroFinder : public Finder {
    std::vector<uint8_t> m_zeroes;
    int m_width = 150;

    public:

    ZeroFinder(size_t step){
        m_step = step;
        m_zeroes.resize(ZERO_CHUNK_SIZE);
    }

    void process(void* mem_start, size_t mem_size) override {
        m_verbosity = -2; // disable progress indicator

        char* mem_end = (char*)mem_start + mem_size;
        start(mem_start, mem_size, 1);

        int x = 0, nz = 0, nnz = 0;
        for( m_ptr = (char*)mem_start, row_header(); m_ptr < mem_end && !g_stop; m_ptr += m_step ){
            step(); // for gc
            
            if( is_zeroes( m_ptr, (m_ptr + m_step) > mem_end ? (mem_end - m_ptr) : m_step )){
                nnz++;
                putc('.', stdout);
            } else {
                nz++;
                putc('#', stdout);
            }

            if( x >= m_width ){
                if( nz == 0 || nnz == 0 ){
                    putc(0x0d, stdout);
                } else {
                    putc(0x0a, stdout);
                }
                row_header();
                x = nz = nnz = 0;
            } else {
                x++;
            }
            
            fflush(stdout);
        }
        if( x != 0 ){
            putc(0x0a, stdout);
        }
        finish();
    }

    private:

    void row_header(){
        printf("[%%] %6s: ", bytes2human(m_ptr-m_start).c_str());
    }

    bool is_zeroes(char* ptr, size_t size ){
        while( size != 0 ){
            if( 0 != memcmp(ptr, &m_zeroes[0], std::min(size, ZERO_CHUNK_SIZE)))
                return false;
            size -= ZERO_CHUNK_SIZE;
            ptr += ZERO_CHUNK_SIZE;
        }
        return true;
    }
};

