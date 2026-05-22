#define ZERO_CHUNK_SIZE 4*1024*1024UL

class ZeroFinder : public Finder {
    std::vector<uint8_t> m_zeroes;
    int m_width = 140;
    int m_x = 0, m_nz = 0, m_nnz = 0;

    public:
    ZeroFinder(size_t step){
        m_step = step;
        m_zeroes.resize(ZERO_CHUNK_SIZE);
    }

    const char* name() const override {
        return "Zero";
    }

    void start() override {
        Finder::start();
        row_header(m_start_pos);
    }

    void finish() override {
        // don't call base intentionally
        if( m_x != 0 ){
            putc(0x0a, stdout);
        }
    }

    size_t get_overlap() const override {
        return 0;
    }

    void process_chunk(const Chunk& chunk) override {
        m_verbosity = -2; // disable progress indicator

        char* chunk_end_ = chunk.data + chunk.size;

        for( char* ptr = chunk.data; ptr < chunk_end_ && !g_stop; ptr += m_step ){
            if( is_zeroes( ptr, (ptr + m_step) > chunk_end_ ? (chunk_end_ - ptr) : m_step )){
                m_nnz++;
                putc('.', stdout);
            } else {
                m_nz++;
                putc('#', stdout);
            }

            if( m_x >= m_width ){
                if( m_nz == 0 || m_nnz == 0 ){
                    putc(0x0d, stdout);
                } else {
                    putc(0x0a, stdout);
                }
                row_header(chunk.data - ptr + chunk.pos);
                m_x = m_nz = m_nnz = 0;
            } else {
                m_x++;
            }
            
            fflush(stdout);
        }
    }

    private:

    void row_header(size_t pos){
        printf("[%%] %6s: ", bytes2human(pos).c_str());
    }

    bool is_zeroes(char* ptr, size_t size ){
        while( size != 0 ){
            size_t cmp_size = std::min(size, ZERO_CHUNK_SIZE);
            if( 0 != memcmp(ptr, &m_zeroes[0], cmp_size))
                return false;
            size -= cmp_size;
            ptr += cmp_size;
        }
        return true;
    }
};

