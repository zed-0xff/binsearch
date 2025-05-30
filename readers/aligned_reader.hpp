class AlignedReader : public SimpleReader {
    uint64_t m_align;
    uint64_t m_mask;

    static uint64_t align2mask(uint64_t align) {
        return ~(align - 1);
    }

    public:
    AlignedReader(const std::string& path, uint64_t start, uint64_t align) :
            m_align(align),
            m_mask(align2mask(align)),
            SimpleReader(path, start & align2mask(align))
    {
        if( align <= 1 )
            throw std::runtime_error("AlignedReader(): align must be greater than 1");

        m_buf.resize(BUF_SIZE + align*2);
    }

    const char* name() const override {
        return "Aligned";
    }

    // lower bound
    size_t aligned_offset(size_t offset) const {
        return offset & m_mask;
    }

    // upper bound
    size_t aligned_size(size_t size) const {
        return (size + m_align - 1) & m_mask;
    }

    void set_overlap(int overlap) override {
        m_overlap = aligned_size(overlap);
    }

    std::string to_string() const override {
        std::string s = SimpleReader::to_string();
        if (s.back() == '}') {
            s.pop_back();
            if (s.back() == ' ')
                s.pop_back();
        }
        char buf[0x100];
        snprintf(buf, sizeof(buf), "%s, align=0x%" PRIx64 " }", s.c_str(), m_align);
        return buf;
    }
};
