struct  __attribute__((packed)) ext4_extent_header {
    uint16_t eh_magic;      // Magic number for identification, should be 0xF30A
    uint16_t eh_entries;    // Number of valid entries following the header
    uint16_t eh_max;        // Maximum number of entries that could follow the header
    uint16_t eh_depth;      // Depth of this extent node in the extent tree. 0 = leaves
    uint32_t eh_generation; // Generation of the tree
};

// If eh_depth = 0 (Leaf Node)
struct __attribute__((packed)) ext4_extent {
    uint32_t ee_block;    // First file block number that this extent covers
    uint16_t ee_len;      // Number of blocks covered by the extent
    uint16_t ee_start_hi; // Upper 16 bits of the block number to which this extent points
    uint32_t ee_start_lo; // Lower 32 bits of the block number to which this extent points
};

// If eh_depth > 0 (Internal Node)
struct __attribute__((packed)) ext4_extent_idx {
    uint32_t ei_block;   // First file block number that the tree rooted at the pointed block covers
    uint32_t ei_leaf_lo; // Lower 32 bits of the block number pointing to the extent block
    uint16_t ei_leaf_hi; // Upper 16 bits of the block number pointing to the extent block
    uint16_t ei_unused;  // Unused
};

class Ext4Finder : public Finder {
    public:

    Ext4Finder(){
    }

    const char* name() const override {
        return "Ext4";
    }

    size_t get_overlap() const override {
        return m_step >= sizeof(ext4_extent_header) ? 0 : (sizeof(ext4_extent_header) - 1);
    }

    void process_chunk(const Chunk& chunk) override {
        char* chunk_end_ = chunk.data + chunk.size;

        int x = 0;
        for( char* ptr = chunk.data; ptr < chunk_end_ && !g_stop; ptr += m_step ){
            if( is_valid_hdr((ext4_extent_header*)ptr) ){
                m_nfound++;
                print_header((ext4_extent_header*)ptr, ptr - chunk.data + chunk.pos);
            }
        }
    }

    protected:

    bool is_valid_hdr(ext4_extent_header* hdr){
        return hdr->eh_magic == 0xF30A
            && hdr->eh_entries <= hdr->eh_max
            && hdr->eh_depth <= 4;
    }

    void print_header(ext4_extent_header* hdr, size_t offset){
        printf("%12lx:", offset);
        printf(" %d/%d entries, depth %d, gen %d : ", hdr->eh_entries, hdr->eh_max, hdr->eh_depth, hdr->eh_generation);

        if( hdr->eh_depth == 0 ){
            print_leaf_nodes((ext4_extent*)(hdr+1), hdr->eh_entries);
        } else {
            print_internal_nodes((ext4_extent_idx*)(hdr+1), hdr->eh_entries);
        }
    }

    void print_leaf_nodes(ext4_extent* extents, int n){
        for( int i=0; i<n; i++ ){
            printf("[ ee_block: %d, ee_len: %d, ee_start: %" PRIu64 " ]",
                extents[i].ee_block,
                extents[i].ee_len,
                (uint64_t)extents[i].ee_start_hi << 32 | extents[i].ee_start_lo);
        }
        puts("");
    }

    void print_internal_nodes(ext4_extent_idx* extents, int n){
        for( int i=0; i<n; i++ ){
            printf("[ ei_block: %d, ei_leaf: %" PRIu64 ", unused: %d ]",
                extents[i].ei_block,
                (uint64_t)extents[i].ei_leaf_hi << 32 | extents[i].ei_leaf_lo,
                extents[i].ei_unused);
        }
        puts("");
    }
};

