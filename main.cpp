#include "finders/finder.hpp"
#include "finders/zero_finder.hpp"
#include "finders/little2_hash_finder.hpp"
#include "finders/md5_hash_finder.hpp"
#include "finders/ext4_finder.hpp"
#include "finders/veeam_page_finder.hpp"
#include "finders/veeam_slot_finder.hpp"
#include "finders/zfs_finder.hpp"

#include "readers/reader.hpp"

#include "file_or_dev_size.hpp"
#include "glob.hpp"

#include <algorithm>
#include <set>
#include <dirent.h>
#include <fcntl.h>
#include <getopt.h>
#include <limits.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <sys/stat.h>
#include <unistd.h>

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
    PT_UNICODE_STRING,
    PT_ANY_STRING
};

bool g_stop = false;

void signalHandler(int signum) {
    // extra linefeed to keep the last progress line
    printf("\n[^] Interrupt signal (%d) received. Exiting gracefully...\n", signum);
    g_stop = true;
    Finder::stop();
}

std::string ascii2unicode(const std::string& str) {
    std::string unicode_str;
    for (char c : str) {
        unicode_str.push_back(c);
        unicode_str.push_back(0); // add null byte for 16-bit encoding
    }
    return unicode_str;
}

// Append regular files of directory `dir` to `out`, sorted by name; with `recursive`, descend
// into subdirectories in place (symlink loops are avoided by tracking visited directories).
// Returns false if `dir` itself could not be opened.
static bool collect_files(const std::string& dir, const std::string& rel, bool recursive, const GlobSet& globs,
                          std::vector<std::string>& out, std::set<std::pair<dev_t, ino_t>>& visited) {
    struct stat dst;
    if( stat(dir.c_str(), &dst) == 0 && !visited.insert({dst.st_dev, dst.st_ino}).second ){
        return true; // already visited
    }
    DIR* d = opendir(dir.c_str());
    if( !d ){
        fprintf(stderr, "Error opening directory %s: %s\n", dir.c_str(), strerror(errno));
        return false;
    }
    std::vector<std::string> names;
    while( struct dirent* de = readdir(d) ){
        if( strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0 ){
            names.push_back(de->d_name);
        }
    }
    closedir(d);
    std::sort(names.begin(), names.end());

    std::string base = dir;
    if( base.back() != '/' ){
        base += '/';
    }
    for( const std::string& name : names ){
        std::string path = base + name;
        std::string rel_path = rel.empty() ? name : rel + "/" + name;
        struct stat st;
        if( stat(path.c_str(), &st) != 0 ){
            continue;
        }
        if( S_ISREG(st.st_mode) ){
            if( globs.allowed(rel_path, name, false) ){
                out.push_back(path);
            }
        } else if( recursive && S_ISDIR(st.st_mode) ){
            if( !globs.allowed(rel_path, name, true) ){
                continue;
            }
            collect_files(path, rel_path, recursive, globs, out, visited); // errors are reported, traversal continues
        }
    }
    return true;
}

void print_usage(int retcode) {
    printf("Usage: binsearch [options] -p PATTERN [-p PATTERN ..] <path1> [path2 ..]\n");
    printf("       binsearch [options] -f PATH [-f PATH ..] <pattern1> [pattern2 ..]\n");
    printf("  (-p and -f are mutually exclusive for positionals: with -p, positionals are paths;\n");
    printf("   with -f, positionals are patterns; with both, no positionals are allowed)\n");
    printf("\n");
    printf("  -p, --pattern PATTERN          pattern to search for, may be repeated\n");
    printf("  -f, --file PATH                file, directory or device to search in, may be repeated\n");
    printf("                                 PATH/PATTERN '-' reads the set from stdin, one entry per line\n");
    printf("  -0, --null                     stdin entries are separated by \\0 instead of newline\n");
    printf("  -r, --recursive                descend into subdirectories of directory paths\n");
    printf("  -g, --glob GLOB                ripgrep-style glob filter for files found in directories, may be repeated:\n");
    printf("                                 '-g *.bin' reads only matching files, '-g !*.md' / '-g !.git' skips matching\n");
    printf("                                 files and directories; the last matching glob wins\n");
    printf("  -s, --split STRING             split every pattern by STRING into several patterns (default: no split)\n");
    printf("  -t, --pattern-type TYPE        [bin|int|ascii|unicode|text] (default: bin)\n");
    printf("                                 bin:     binary data (hex)\n");
    printf("                                 int:     reverses byte order\n");
    printf("                                 ascii:   search for arbitrary ASCII text\n");
    printf("                                 unicode: convert argument to 16-bit encoding, i.e. UCS-2\n");
    printf("                                 text:    try all supported encodings\n");
    puts("");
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
        {"pattern",           required_argument, 0, 'p'},
        {"file",              required_argument, 0, 'f'},
        {"split",             required_argument, 0, 's'},
        {"null",              no_argument, 0, '0'},
        {"recursive",         no_argument, 0, 'r'},
        {"glob",              required_argument, 0, 'g'},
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
    std::vector<std::string> opt_patterns; // from -p
    std::vector<std::string> opt_files;    // from -f
    bool stdin_p = false, stdin_f = false; // "-p -" / "-f -": read the set from stdin
    GlobSet globs;                         // -g: filters for files found in directories
    bool recursive = false;                // -r: descend into subdirectories
    bool null_sep = false;                 // -0: stdin entries are \0-separated instead of newline-separated
    std::string splitter;                  // from -s, empty = no splitting
    bool zfs_requested = false;
    int zfs_level = -1;
    int64_t zfs_max_psize = -1;

    while ((opt = getopt_long(argc, argv, "0af:g:hH:p:qrs:t:vw:z", long_options, &option_index)) != -1) {
        switch (opt) {
            case '0': null_sep = true; break;
            case 'r': recursive = true; break;
            case 'g': globs.add(optarg); break;
            case 'p':
                if( strcmp(optarg, "-") == 0 ) stdin_p = true; else opt_patterns.push_back(optarg);
                break;
            case 'f':
                if( strcmp(optarg, "-") == 0 ) stdin_f = true; else opt_files.push_back(optarg);
                break;
            case 's':
                if( *optarg == '\0' ){
                    fprintf(stderr, "Error: empty splitter\n");
                    exit(1);
                }
                splitter = optarg;
                break;
            case 'a': offsets_mode = "ab"; break;
            case 'h': print_usage(EXIT_SUCCESS); break;
            case 'H': {
                char* end;
                long val = strtol(optarg, &end, 10);
                if (*end != '\0' || val <= 0 || val > 65536) {
                    fprintf(stderr, "Error: invalid hexdump width: %s\n", optarg);
                    exit(1);
                }
                hexdump_width = (int)val;
                break;
            }
            case 'v': verbosity++; break;
            case 'w': offsets_fname = optarg; break;
            case 'q': verbosity--; break;
            case 't': 
                  switch( *optarg ) {
                      case 'i':
                          pattern_type = PT_HEX_INT;
                          break;
                      case 'a':
                          pattern_type = PT_ASCII_STRING;
                          break;
                      case 'u':
                          pattern_type = PT_UNICODE_STRING;
                          break;
                      case 't':
                          pattern_type = PT_ANY_STRING;
                          break;
                      case 'b':
                          pattern_type = PT_HEX_BYTES;
                          break;
                      default:
                          print_usage(EXIT_FAILURE);
                          break;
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
                    zfs_requested = true;
                }
                if (strcmp(long_options[option_index].name, "zfs-blkptr-level") == 0){
                    if( !zfs_requested ){
                        printf("Error: --%s must be after --find-zfs-blkptr\n", long_options[option_index].name);
                        exit(1);
                    }
                    zfs_level = atoi(optarg);
                }
                if (strcmp(long_options[option_index].name, "zfs-blkptr-max-psize") == 0){
                    if( !zfs_requested ){
                        printf("Error: --%s must be after --find-zfs-blkptr\n", long_options[option_index].name);
                        exit(1);
                    }
                    zfs_max_psize = (int64_t)human2bytes(optarg);
                }
                break;
            default:
                print_usage(EXIT_FAILURE);
        }
    }

    if( stdin_p && stdin_f ){
        fprintf(stderr, "Error: stdin can feed only one of -p - / -f -\n");
        return 1;
    }
    if( stdin_p || stdin_f ){
        // read all of stdin, split into entries by newline (or \0 with -0), skip empty entries
        const char sep = null_sep ? '\0' : '\n';
        std::string data;
        char buf[65536];
        size_t n;
        while( (n = fread(buf, 1, sizeof(buf), stdin)) > 0 ){
            data.append(buf, n);
        }
        std::vector<std::string>& dst = stdin_p ? opt_patterns : opt_files;
        size_t pos = 0;
        while( pos < data.size() ){
            size_t end = data.find(sep, pos);
            if( end == std::string::npos ) end = data.size();
            size_t stop = end;
            if( !null_sep && stop > pos && data[stop-1] == '\r' ){
                stop--; // CRLF line ending
            }
            if( stop > pos ){
                dst.push_back(data.substr(pos, stop - pos));
            }
            pos = end + 1;
        }
        if( dst.empty() ){
            fprintf(stderr, "Error: no %s read from stdin\n", stdin_p ? "patterns" : "files");
            return 1;
        }
    }

    std::vector<std::string> patterns;
    std::vector<std::string> paths;
    if( mode != FIND_ZEROES && mode != FIND_EXT4 && mode != FIND_VEEAM_PAGES && mode != FIND_VEEAM_SLOTS && mode != FIND_ZFS_BLKPTR ){
        const int npos = argc - optind;
        if( opt_patterns.empty() && opt_files.empty() ){
            fprintf(stderr, "Error: specify patterns with -p and/or files with -f\n");
            print_usage(EXIT_FAILURE);
        }
        if( !opt_patterns.empty() && !opt_files.empty() ){
            if( npos > 0 ){
                fprintf(stderr, "Error: unexpected positional argument '%s' when both -p and -f are given\n", argv[optind]);
                return 1;
            }
            patterns = opt_patterns;
            paths = opt_files;
        } else if( !opt_patterns.empty() ){
            // -p only: positionals are paths
            if( npos < 1 ){
                fprintf(stderr, "Error: no files to search in (give paths or use -f)\n");
                return 1;
            }
            patterns = opt_patterns;
            for(int i=optind; i<argc; i++){
                paths.push_back(argv[i]);
            }
        } else {
            // -f only: positionals are patterns
            if( npos < 1 ){
                fprintf(stderr, "Error: no patterns given (give patterns or use -p)\n");
                return 1;
            }
            paths = opt_files;
            for(int i=optind; i<argc; i++){
                patterns.push_back(argv[i]);
            }
        }

        if( !splitter.empty() ){
            std::vector<std::string> split_patterns;
            for( const std::string& p : patterns ){
                size_t pos = 0;
                while( true ){
                    size_t at = p.find(splitter, pos);
                    split_patterns.push_back(p.substr(pos, at == std::string::npos ? at : at - pos));
                    if( at == std::string::npos ) break;
                    pos = at + splitter.size();
                }
            }
            patterns.swap(split_patterns);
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
                // keep as-is
                break;
            case PT_UNICODE_STRING:
                for(int i=0; i<patterns.size(); i++){
                    patterns[i] = ascii2unicode(patterns[i]);
                }
                break;
            case PT_ANY_STRING:
                {
                    size_t npatterns = patterns.size(); // size before conversion
                    for(int i=0; i<npatterns; i++){
                        patterns.push_back(ascii2unicode(patterns[i]));
                    }
                }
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
    } else {
        // no patterns needed: files from -f plus positionals
        paths = opt_files;
        for(int i=optind; i<argc; i++){
            paths.push_back(argv[i]);
        }
        if( paths.empty() ){
            fprintf(stderr, "Error: no files to search in\n");
            print_usage(EXIT_FAILURE);
        }
    }

    FILE* offsets_file = nullptr;

    auto process_file = [&](const char* fname) -> bool {
        int fd = open(fname, O_RDONLY);
        if (fd == -1) {
            fprintf(stderr, "Error opening %s: %s\n", fname, strerror(errno));
            return false;
        }

        uint64_t size = getFileOrDeviceSize(fd);
        if (size == 0) {
            if (verbosity >= -1) {
                fprintf(stderr, "[?] getFileOrDeviceSize(%d) returned 0\n", fd);
            }
            close(fd);
            return false;
        }

        std::unique_ptr<Finder> finder;
        switch( mode ){
            case FIND_PATTERN:
                finder.reset(Finder::create_bin(patterns, step, shift));
                break;
            case FIND_ZEROES:
                finder.reset(new ZeroFinder(step));
                break;
            case FIND_L2_HASH:
                finder.reset(new Little2HashFinder(patterns));
                break;
            case FIND_MD5_HASH:
                finder.reset(new MD5HashFinder(patterns));
                break;
            case FIND_EXT4:
                finder.reset(new Ext4Finder());
                break;
            case FIND_VEEAM_PAGES:
                finder.reset(new VeeamPageFinder());
                break;
            case FIND_VEEAM_SLOTS:
                finder.reset(new VeeamSlotFinder());
                break;
            case FIND_ZFS_BLKPTR: {
                ZFSBlkPtrFinder* zfs = new ZFSBlkPtrFinder();
                zfs->set_level(zfs_level);
                zfs->set_max_psize(zfs_max_psize);
                finder.reset(zfs);
                break;
            }
            default:
                throw std::invalid_argument("invalid mode");
        }

        if( offsets_file ){
            finder->set_offsets_file(offsets_file);
        }

        finder->set_start_pos(start);
        finder->set_total_size(size);
        finder->set_step(step);
        finder->set_hexdump_width(hexdump_width);

        auto reader = Reader::create(fname, start, getDeviceAlign(fd));
        reader->set_overlap(finder->get_overlap());
        reader->set_stride(step);

        if (verbosity >= 0) {
            printf("[*] processing %s: reader=%s, finder=%s, start=%s, size=%s, step=%s, patterns=%zu",
                fname,
                reader->to_string().c_str(),
                finder->name(),
                bytes2human(start).c_str(),
                bytes2human(size).c_str(),
                bytes2human(step).c_str(),
                (size_t)patterns.size()
            );
        }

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

        if (verbosity >= 0) {
            puts("");
            fflush(stdout);
        }

        finder->set_verbosity(verbosity);

        signal(SIGINT, signalHandler);

        Chunk chunk;
        finder->start();
        while (!g_stop && reader->next_chunk(chunk)){
            finder->update_progress(chunk.pos);
            finder->process_chunk(chunk);
        }
        finder->finish();
        close(fd);

        if (verbosity < 0) {
            const auto nfound = finder->get_nfound();
            if (verbosity == -1 || nfound > 0) {
                printf("%8ld  %s\n", nfound, fname);
            }
        }

        return true;
    };

    if( offsets_fname ){
        offsets_file = fopen(offsets_fname, offsets_mode.c_str());
        if( !offsets_file ){
            fprintf(stderr, "Error opening %s: %s\n", offsets_fname, strerror(errno));
            return 1;
        }
    }

    // directories are expanded to their regular files (sorted); other paths are used as-is
    std::vector<std::string> fnames;
    for( const std::string& target : paths ){
        struct stat st;
        if( stat(target.c_str(), &st) == 0 && S_ISDIR(st.st_mode) ){
            std::vector<std::string> found;
            std::set<std::pair<dev_t, ino_t>> visited;
            if( !collect_files(target, "", recursive, globs, found, visited) ){
                return 1;
            }
            if( found.empty() ){
                fprintf(stderr, "Error: no files found in %s\n", target.c_str());
                return 1;
            }
            fnames.insert(fnames.end(), found.begin(), found.end());
        } else {
            fnames.push_back(target);
        }
    }

    int retcode = 0;
    for( const std::string& file : fnames ){
        if( g_stop ){
            break;
        }
        if( !process_file(file.c_str()) ){
            retcode = 1;
        }
    }

    if( offsets_file ){
        fclose(offsets_file);
        offsets_file = nullptr;
    }

    return retcode;
}
