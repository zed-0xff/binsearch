#include "finders/finder.hpp"
#include "finders/zero_finder.hpp"
#include "finders/little2_hash_finder.hpp"
#include "finders/md5_hash_finder.hpp"
#include "finders/ext4_finder.hpp"
#include "finders/veeam_page_finder.hpp"
#include "finders/veeam_slot_finder.hpp"
#include "finders/zfs_finder.hpp"

#include <fcntl.h>
#include <getopt.h>
#include <limits.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef __FreeBSD__
#include <sys/disk.h> // DIOCGMEDIASIZE
#else
#include <linux/fs.h>
#endif

enum Mode {
    FIND_PATTERN,
    FIND_ZEROES,
    FIND_L2_HASH,
    FIND_MD5_HASH,
    FIND_EXT4,
    FIND_VEEAM_PAGES,
    FIND_VEEAM_SLOTS,
    FIND_ZFS_BLKPTR,
};

enum PatternType {
    PT_HEX_BYTES,
    PT_HEX_INT,
    PT_ASCII_STRING,
};

uint64_t getFileOrDeviceSize(int fd) {
    struct stat st;
    uint64_t size = 0; // Using 0 as error indicator
    
    // Use fstat() to get file status with the open file descriptor
    if (fstat(fd, &st) == 0) {
        if (S_ISREG(st.st_mode)) {
            // It's a regular file
            size = (uint64_t)st.st_size;
#ifdef __FreeBSD__
        } else if (S_ISCHR(st.st_mode)) { // disks are character devices on FreeBSD
            off_t mediasize = 0;
            if (ioctl(fd, DIOCGMEDIASIZE, &mediasize) == -1) {
                perror("ioctl DIOCGMEDIASIZE");
                return 0;
            }
            size = (uint64_t)mediasize;
#else
        } else if (S_ISBLK(st.st_mode)) {
            if (ioctl(fd, BLKGETSIZE64, &size) == -1) {
                perror("Error getting device size");
                return 0; // Return 0 to indicate error
            }
#endif
        } else {
            fprintf(stderr, "[?] unsupported st_mode 0x%x\n", st.st_mode);
        }
    } else {
        perror("Error getting file status");
        return 0; // Return 0 to indicate error
    }

    return size;
}

void signalHandler(int signum) {
    // extra linefeed to keep the last progress line
    printf("\n[^] Interrupt signal (%d) received. Exiting gracefully...\n", signum);
    Finder::stop();
}

void print_usage(int retcode) {
    printf("Usage: binsearch [options] <image_or_device_fname> <pattern1> .. [patterN]\n");
    printf("  -t, --pattern-type TYPE        [bin|int|text] (default: bin)\n");
    printf("                                 int: reverses byte order\n");
    printf("                                 text: search for arbitrary ASCII text\n");
    printf("  -h, --help                     show this help message and exit\n");
    printf("      --start OFFSET             start search from specified offset (default: 0)\n");
    printf("      --block-size BLOCK_SIZE    calculate block-based stuff using this block size (default: None)\n");
    printf("      --step SIZE                advance by SIZE bytes (default: 1)\n");
    printf("      --shift OFFSET             look for the pattern at specified OFFSET in the block (default: 0)\n");
    printf("  -H, --hexdump-width WIDTH      number of data bytes to show when pattern is found (default: %d)\n", DEFAULT_HEXDUMP_WIDTH);
    printf("\n");
    printf("  -w  --write-bin-offsets FNAME  write offsets of found data as uint64 to specified file\n");
    printf("  -a  --append                   append to file (default: overwrite)\n");
    printf("\n");
    printf("  -q, --quiet                    decrease verbosity\n");
    printf("  -v, --verbose                  increase verbosity\n");
    printf("\n");
    printf("  -z  --find-zeroes              find continuous zero regions instead of searching for a pattern\n");
    printf("      --find-l2hash              find the block with specified little2 hash\n");
    printf("      --find-md5                 find the block with specified md5 hash\n");
    printf("      --find-ext4                find ext4 extents\n");
    printf("      --find-veeam-pages         find veeam 4kb VBlob pages prefixed with MD5 hash\n");
    printf("      --find-veeam-slots         find veeam VBK CSlotHdr prefixed with vcrc32\n");
    printf("\n");
    printf("      --find-zfs-blkptr          find ZFS blkptr_t\n");
    printf("      --zfs-blkptr-level LVL     find only blkptrs of this level (default: any level)\n");
    printf("      --zfs-blkptr-max-psize X   find only blkptrs smaller than X (default: any size)\n");
    exit(retcode);
}

int main(int argc, char* argv[]) {
    static struct option long_options[] = {
        {"help",              no_argument, 0, 'h'},
        {"verbose",           no_argument, 0, 'v'},
        {"quiet",             no_argument, 0, 'q'},

        {"write-bin-offsets", required_argument, 0, 'w'},
        {"append",            no_argument, 0, 'a'},

        {"pattern-type",      required_argument, 0, 't'},
        {"start",             required_argument, 0, 0},
        {"step",              required_argument, 0, 0},
        {"block-size",        required_argument, 0, 0},
        {"shift",             required_argument, 0, 0},
        {"hexdump-width",     required_argument, 0, 'H'},

        {"find-zeroes",       no_argument, 0, 'z'},
        {"find-l2hash",       no_argument, 0, 0},
        {"find-md5",          no_argument, 0, 0},
        {"find-ext4",         no_argument, 0, 0},
        {"find-veeam-pages",  no_argument, 0, 0},
        {"find-veeam-slots",  no_argument, 0, 0},

        {"find-zfs-blkptr",   optional_argument, 0, 0},
        {"zfs-blkptr-level",  required_argument, 0, 0},
        {"zfs-blkptr-max-psize", required_argument, 0, 0},

        {0, 0, 0, 0}
    };
    int opt;
    size_t start = 0, step = 1, shift = 0, block_size = 0;
    Mode mode = FIND_PATTERN;
    PatternType pattern_type = PT_HEX_BYTES;
    int verbosity = 0;
    const char* offsets_fname = nullptr;
    std::string offsets_mode = "wb";
    int option_index = 0;
    int hexdump_width = DEFAULT_HEXDUMP_WIDTH;
    Finder* finder = nullptr;

    while ((opt = getopt_long(argc, argv, "ahH:qt:vw:z", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'a': offsets_mode = "ab"; break;
            case 'h': print_usage(EXIT_SUCCESS); break;
            case 'H': hexdump_width = atoi(optarg); break;
            case 'v': verbosity++; break;
            case 'w': offsets_fname = optarg; break;
            case 'q': verbosity--; break;
            case 't': 
                if( 0 == strcmp(optarg, "int") ){
                    pattern_type = PT_HEX_INT;
                } else if( 0 == strcmp(optarg, "text") ){
                    pattern_type = PT_ASCII_STRING;
                } else if( 0 != strcmp(optarg, "bin") ){
                    print_usage(EXIT_FAILURE);
                }
                break;
            case 'z':
                mode = FIND_ZEROES;
                if( step == 1 ){
                    step = ZERO_CHUNK_SIZE;
                }
                break;
            case 0:
                if (strcmp(long_options[option_index].name, "start") == 0)
                    start = human2bytes(optarg);
                if (strcmp(long_options[option_index].name, "step") == 0)
                    step = human2bytes(optarg);
                if (strcmp(long_options[option_index].name, "block-size") == 0)
                    block_size = human2bytes(optarg);
                if (strcmp(long_options[option_index].name, "shift") == 0)
                    shift = human2bytes(optarg);
                if (strcmp(long_options[option_index].name, "find-l2hash") == 0)
                    mode = FIND_L2_HASH;
                if (strcmp(long_options[option_index].name, "find-md5") == 0)
                    mode = FIND_MD5_HASH;
                if (strcmp(long_options[option_index].name, "find-ext4") == 0)
                    mode = FIND_EXT4;
                if (strcmp(long_options[option_index].name, "find-veeam-pages") == 0){
                    mode = FIND_VEEAM_PAGES;
                    if( step == 1 ){
                        step = VEEAM_PAGE_SIZE;
                    }
                }
                if (strcmp(long_options[option_index].name, "find-veeam-slots") == 0){
                    mode = FIND_VEEAM_SLOTS;
                    if( step == 1 ){
                        step = VEEAM_PAGE_SIZE;
                    }
                }
                if (strcmp(long_options[option_index].name, "find-zfs-blkptr") == 0){
                    mode = FIND_ZFS_BLKPTR;
                    finder = new ZFSBlkPtrFinder();
                }
                if (strcmp(long_options[option_index].name, "zfs-blkptr-level") == 0){
                    if( finder == nullptr ){
                        printf("Error: --%s must be after --find-zfs-blkptr\n", long_options[option_index].name);
                        exit(1);
                    }
                    int level = atoi(optarg);
                    ((ZFSBlkPtrFinder*)finder)->set_level(level);
                }
                if (strcmp(long_options[option_index].name, "zfs-blkptr-max-psize") == 0){
                    if( finder == nullptr ){
                        printf("Error: --%s must be after --find-zfs-blkptr\n", long_options[option_index].name);
                        exit(1);
                    }
                    uint64_t max_psize = human2bytes(optarg);
                    ((ZFSBlkPtrFinder*)finder)->set_max_psize(max_psize);
                }
                break;
            default:
                print_usage(EXIT_FAILURE);
        }
    }

    // always need at least one positional argument
    if( argc - optind < 1 ){
        print_usage(EXIT_FAILURE);
    }

    std::vector<std::string> patterns;
    if( mode != FIND_ZEROES && mode != FIND_EXT4 && mode != FIND_VEEAM_PAGES && mode != FIND_VEEAM_SLOTS && mode != FIND_ZFS_BLKPTR ){
        if( argc - optind < 2 ){
            print_usage(EXIT_FAILURE);
        }

        for(int i=optind+1; i<argc; i++){
            patterns.push_back(argv[i]);
        }

        switch( pattern_type ){
            case PT_HEX_BYTES:
                for(int i=0; i<patterns.size(); i++){
                    patterns[i] = Finder::hex2bin(patterns[i]);
                }
                break;
            case PT_HEX_INT:
                for(int i=0; i<patterns.size(); i++){
                    std::string bin_pattern = Finder::hex2bin(patterns[i]);
                    std::reverse(bin_pattern.begin(), bin_pattern.end());
                    patterns[i] = bin_pattern;
                }
                break;
            case PT_ASCII_STRING:
                break;
            default:
                fprintf(stderr, "Error: invalid pattern type\n");
                return 1;
                break;
        }

        for(int i=0; i<patterns.size(); i++){
            if( patterns[i].size() == 0 ){
                fprintf(stderr, "Error: empty pattern #%d\n", i);
                return 1;
            }
        }
    }

    const char *fname = argv[optind];
    int fd = open(fname, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "Error opening %s: %s\n", fname, strerror(errno));
        return 1;
    }

    uint64_t end = getFileOrDeviceSize(fd);
    if (end == 0) {
        fprintf(stderr, "[?] getFileOrDeviceSize(%x) returned 0\n", fd);
        close(fd);
        return 1;
    }
    uint64_t size = end - start;

    int flags = MAP_SHARED;
#ifdef MAP_NORESERVE
    // MAP_NORESERVE (linux)
    // Do not reserve swap space for this mapping.  When swap space is reserved, one has the guarantee that it is possible to modify the mapping.
    // When swap space is not reserved one might get SIGSEGV upon a write if no physical memory is available.
    flags |= MAP_NORESERVE;
#endif
    void* map = mmap(NULL, size, PROT_READ, flags, fd, start);
    if (map == MAP_FAILED) {
        fprintf(stderr, "mmap(NULL, %zx, PROT_READ, %x, %x, %zx): %s\n", size, flags, fd, start, strerror(errno));
        close(fd);
        return 1;
    }

    // "After the mmap() call has returned, the file descriptor, fd, can be closed immediately without invalidating the mapping."
    close(fd);

    madvise(map, size, MADV_DONTNEED);   // disable caching
    madvise(map, size, MADV_SEQUENTIAL);

    switch( mode ){
        case FIND_PATTERN:
            finder = Finder::create_bin(patterns);
            break;
        case FIND_ZEROES:
            finder = new ZeroFinder(step);
            break;
        case FIND_L2_HASH:
            finder = new Little2HashFinder(patterns);
            break;
        case FIND_MD5_HASH:
            finder = new MD5HashFinder(patterns);
            break;
        case FIND_EXT4:
            finder = new Ext4Finder();
            break;
        case FIND_VEEAM_PAGES:
            finder = new VeeamPageFinder();
            break;
        case FIND_VEEAM_SLOTS:
            finder = new VeeamSlotFinder();
            break;
        case FIND_ZFS_BLKPTR:
            break;
        default:
            throw std::invalid_argument("invalid mode");
    }

    FILE* offsets_file = nullptr;
    if( offsets_fname ){
        offsets_file = fopen(offsets_fname, offsets_mode.c_str());
        if( !offsets_file ){
            fprintf(stderr, "Error opening %s: %s\n", offsets_fname, strerror(errno));
            return 1;
        }
        finder->set_offsets_file(offsets_file);
    }

    printf("[*] processing %s: start=%s, size=%s, step=%s, patterns=%ld", fname, bytes2human(start).c_str(), bytes2human(size).c_str(), bytes2human(step).c_str(), patterns.size());
    finder->set_start(start);
    finder->set_step(step);
    finder->set_hexdump_width(hexdump_width);

    if( shift != 0 ){
        printf(", shift=%s", bytes2human(shift).c_str());
        finder->set_shift(shift);
    }
    if( block_size != 0 ){
        printf(", block_size=%s", bytes2human(block_size).c_str());
        finder->set_block_size(block_size);
    }
    if( offsets_file ){
        printf(", offsets_file=\"%s\", mode=\"%s\"", offsets_fname, offsets_mode.c_str());
    }
    puts("");
    fflush(stdout);

    finder->set_verbosity(verbosity);

    signal(SIGINT, signalHandler);
    finder->process(map, size);

    if( offsets_file ){
        fclose(offsets_file);
        offsets_file = nullptr;
    }

    munmap(map, size);

    return 0;
}

