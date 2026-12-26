#pragma once
#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

#ifdef __linux__
#include <linux/fiemap.h>
#include <linux/fs.h>   // FS_IOC_FIEMAP
#include <sys/ioctl.h>
#endif

// Tells where the allocated (data) regions of a regular file are, so that the
// readers can skip holes: a hole reads as zeroes, so there is nothing to find
// in there but takes time to read.
//
// Primary source of hole information is lseek(SEEK_DATA/SEEK_HOLE). Some
// filesystems (e.g. CIFS) do not implement it, so on Linux FIEMAP (the ioctl
// behind filefrag) is used as a fallback. If neither works, or the fd is not a
// regular file, the map is disabled and next_data() reports the whole file as data.
//
// NB: the lseek() variant moves the file offset of the fd, use pread().
class SparseMap {
    struct Extent { uint64_t start, end; };

    enum Mode { NONE, LSEEK, EXTENTS };

    // upper bound for the FIEMAP extent list (16 bytes each), give up on huge maps
    static constexpr size_t MAX_EXTENTS = 1u << 20;

    int m_fd = -1;
    uint64_t m_size = 0;
    Mode m_mode = NONE;
    std::vector<Extent> m_extents;

public:
    void init(int fd) {
        m_fd = fd;
        m_mode = NONE;
        m_extents.clear();

        struct stat st;
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0)
            return;
        m_size = (uint64_t)st.st_size;

#ifdef SEEK_HOLE
        if (lseek(fd, 0, SEEK_HOLE) != (off_t)-1) {
            m_mode = LSEEK;
            return;
        }
#endif
#ifdef __linux__
        if (load_fiemap())
            m_mode = EXTENTS;
#endif
    }

    bool enabled() const { return m_mode != NONE; }

    // Finds the first data region [start, end) that has bytes at or after `off`.
    // Returns false if there is no more data in the file.
    bool next_data(uint64_t off, uint64_t& start, uint64_t& end) {
        if (m_mode == NONE) {
            start = off;
            end = UINT64_MAX;
            return true;
        }
        if (off >= m_size)
            return false;

        if (m_mode == EXTENTS) {
            auto it = std::upper_bound(m_extents.begin(), m_extents.end(), off,
                [](uint64_t o, const Extent& e) { return o < e.end; });
            for (; it != m_extents.end(); ++it) {
                uint64_t s = std::max(it->start, off), e = std::min(it->end, m_size);
                if (s < e) {
                    start = s;
                    end = e;
                    return true;
                }
            }
            return false;
        }

#ifdef SEEK_HOLE
        off_t s = lseek(m_fd, (off_t)off, SEEK_DATA);
        if (s == (off_t)-1) {
            if (errno == ENXIO)
                return false; // the rest of the file is a hole
            m_mode = NONE;    // unexpected, stop skipping holes
            start = off;
            end = UINT64_MAX;
            return true;
        }
        off_t e = lseek(m_fd, s, SEEK_HOLE);
        if (e == (off_t)-1 || (uint64_t)e > m_size || e <= s)
            e = (off_t)m_size;
        start = (uint64_t)s;
        end = (uint64_t)e;
        return true;
#else
        return false; // not reachable, LSEEK mode requires SEEK_HOLE
#endif
    }

private:
#ifdef __linux__
    bool load_fiemap() {
        const size_t BATCH = 1000; // the kernel caps a query to 1000 extents
        std::vector<char> raw(sizeof(struct fiemap) + BATCH * sizeof(struct fiemap_extent));
        struct fiemap* fm = (struct fiemap*)raw.data();
        std::vector<Extent> extents;

        uint64_t q = 0;
        while (q < m_size) {
            memset(fm, 0, sizeof(*fm));
            fm->fm_start = q;
            fm->fm_length = m_size - q;
            // flush delayed allocations, or dirty data may be reported as a hole
            fm->fm_flags = FIEMAP_FLAG_SYNC;
            fm->fm_extent_count = BATCH;

            if (ioctl(m_fd, FS_IOC_FIEMAP, fm) != 0)
                return false;
            if (fm->fm_mapped_extents == 0)
                break; // the rest is a hole

            bool last = false;
            uint64_t next = q;
            for (uint32_t i = 0; i < fm->fm_mapped_extents; i++) {
                const struct fiemap_extent& e = fm->fm_extents[i];
                if (e.fe_flags & FIEMAP_EXTENT_LAST)
                    last = true;
                if (e.fe_length == 0)
                    continue;
                if (extents.size() >= MAX_EXTENTS)
                    return false;
                const uint64_t ext_start = e.fe_logical, ext_end = ext_start + e.fe_length;
                extents.push_back({ext_start, ext_end});
                next = std::max(next, ext_end);
            }
            if (last || next <= q)
                break; // done, or no progress
            q = next;
        }

        m_extents.swap(extents);
        return true;
    }
#endif
};
