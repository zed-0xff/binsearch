# binsearch

A fast binary search tool for scanning disk images and block devices. Useful for data recovery and forensic analysis — locates patterns, known data structures, and hash-verified blocks anywhere in raw storage.

## Features

| Mode | Flag | Description |
|---|---|---|
| Binary pattern | *(default)* | Search for hex, integer, ASCII, Unicode, or multi-encoding patterns |
| Zero regions | `-z` | Map continuous zero regions |
| Little2 hash | `--find-l2hash` | Find blocks matching a 64-bit lookup3 hash |
| MD5 hash | `--find-md5` | Find blocks matching an MD5 hash |
| Ext4 extents | `--find-ext4` | Find ext4 extent tree headers |
| Veeam pages | `--find-veeam-pages` | Find Veeam VBlob 4KB pages (MD5-prefixed) |
| Veeam slots | `--find-veeam-slots` | Find Veeam VBK `CSlotHdr` records (CRC32-prefixed) |
| ZFS blkptr | `--find-zfs-blkptr` | Find ZFS `blkptr_t` structures |

## Build

### CMake (recommended)

```sh
cmake -B build
cmake --build build
cmake --build build --target binsearch_tests
ctest --test-dir build
```

### Make (legacy)

**Linux:**
```sh
make -f Makefile
```

**macOS** (requires Homebrew OpenSSL):
```sh
brew install openssl
make -f Makefile
```

**FreeBSD:**
```sh
gmake -f Makefile
```

## Usage

```
binsearch [options] -p PATTERN [-p PATTERN ...] <path1> [path2...]
binsearch [options] -f PATH [-f PATH ...] <pattern1> [pattern2...]
binsearch [options] -p PATTERN [-p ...] -f PATH [-f ...]
```

Patterns and paths must each come from somewhere, so at least one of `-p` / `-f` is required:

| Given | Positional arguments are |
|---|---|
| `-p` only | paths (files, directories or devices) |
| `-f` only | patterns |
| both | not allowed (error) |
| neither | error (for pattern-less modes such as `-z`, `--find-ext4`: positionals are paths) |

`-s STRING` splits every pattern by `STRING` into several patterns, e.g. `-s '|' -p 'dead|beef' disk.img`. There is no splitting by default.

`-p -` / `-f -` read that set (patterns or paths) from stdin, one entry per line (empty lines are skipped and a trailing `\r` is stripped); with `-0` entries are separated by `\0` instead, e.g. `find . -name '*.img' -print0 | binsearch -0 -f - -p dead`. Only one of them can use stdin. Directories are expanded to their regular files (sorted) and searched in order; add `-r` to descend into subdirectories as well.

`-g/--glob GLOB` (repeatable) filters the files found inside directories, with ripgrep semantics:

- `-g '*.bin' -g '*.ba?'` reads only matching files (directories are still entered everywhere).
- `-g '!*.md' -g '!.git'` skips matching files **and** directories (excluded directories are not entered).
- When several globs match, the last one wins. A glob without `/` matches the base name at any depth; one with `/` is anchored at the searched directory (`-g 'src/**/*.bin'`, `-g '/*.bin'`); a trailing `/` matches directories only.
- Supported syntax: `*`, `?`, `[abc]`, `[!a-z]`, `**`, `{a,b}`, `\` escapes.
- Paths given explicitly (as files) are never filtered; only entries found by expanding a directory are.

### Pattern types (`-t`)

| Type | Description |
|---|---|
| `bin` | Hex bytes, e.g. `deadbeef` *(default)* |
| `int` | Hex integer — bytes reversed, e.g. `efbeadde` finds `deadbeef` |
| `ascii` | Literal ASCII string |
| `unicode` | ASCII argument encoded as UCS-2 (16-bit) |
| `text` | Tries both `ascii` and `unicode` |

### Options

```
-p, --pattern PATTERN          pattern to search for (repeatable)
-f, --file PATH                file/dir/device to search in (repeatable)
-r, --recursive                descend into subdirectories of directory paths
-g, --glob GLOB                ripgrep-style include/exclude glob for files found in directories (repeatable)
-s, --split STRING             split each pattern by STRING (default: no split)
-0, --null                     entries read from stdin (-p - / -f -) are \0-separated
-t, --pattern-type TYPE        bin|int|ascii|unicode|text (default: bin)
    --start OFFSET             start offset (default: 0)
    --block-size BLOCK_SIZE    block size for hash/structured finders
    --step SIZE                scan stride (default: 1)
    --shift OFFSET             pattern offset within block (default: 0)
-H, --hexdump-width WIDTH      bytes shown on match (default: 32)
-w, --write-bin-offsets FILE   write found offsets as uint64 to file
-a, --append                   append to offsets file instead of overwriting
-q, --quiet                    less output
-v, --verbose                  more output

-z, --find-zeroes              find zero regions
    --find-l2hash              find block by little2 hash
    --find-md5                 find block by MD5 hash
    --find-ext4                find ext4 extent headers
    --find-veeam-pages         find Veeam VBlob pages
    --find-veeam-slots         find Veeam VBK slot headers
    --find-zfs-blkptr          find ZFS blkptr_t structures
    --zfs-blkptr-level LVL     filter by blkptr level
    --zfs-blkptr-max-psize X   filter by max physical size
```

### Sparse files

Holes (unallocated regions) of sparse regular files are skipped automatically, so scanning a large, mostly-empty image only reads the allocated data. Holes read as zeroes, therefore:

- a match that starts or ends inside a hole is not found (e.g. a pattern of zero bytes);
- `-z` skips them too, so holes are not shown in the zero-region map;
- skipping needs `lseek(SEEK_HOLE/SEEK_DATA)` or, on Linux, `FIEMAP`; if the filesystem supports neither, the whole file is read as before.

After a hole the scan resumes at the next multiple of `--step` from `--start`, so the stride stays aligned.

### Examples

```sh
# Find a 4-byte magic number in a disk image
binsearch disk.img deadbeef

# Find a little-endian 32-bit integer
binsearch -t int disk.img 0badcafe

# Scan from 1GB offset with 512-byte stride
binsearch --start 1gb --step 512 disk.img cafebabe

# Find all zero regions
binsearch -z /dev/sdb

# Find Veeam slot headers and write offsets to file
binsearch --find-veeam-slots -w offsets.bin /dev/sdb

# Find ZFS block pointers at level 0, physical size ≤ 128KB
binsearch --find-zfs-blkptr --zfs-blkptr-level 0 --zfs-blkptr-max-psize 128kb disk.img
```

## License

MIT License — Copyright (c) 2024-2026 Andrey "Zed" Zaikin. See [LICENSE](LICENSE).
