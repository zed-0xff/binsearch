#include <cstdint>
#include <stdio.h>
#include <sys/stat.h>

///////////////////////////////////////////////////////////////////////////////

#ifdef __APPLE__
#include <sys/disk.h>
#include <sys/ioctl.h>

uint64_t getDeviceAlign(int fd) {
    return 0; // TODO: check
}

uint64_t getDeviceSize(int fd) {
    uint32_t block_size;
    if (ioctl(fd, DKIOCGETBLOCKSIZE, &block_size) == -1) {
        perror("ioctl DKIOCGETBLOCKSIZE");
        return 0;
    }

    uint64_t block_count;
    if (ioctl(fd, DKIOCGETBLOCKCOUNT, &block_count) == -1) {
        perror("ioctl DKIOCGETBLOCKCOUNT");
        return 0;
    }

    return (uint64_t)block_size * block_count;
}
#endif

///////////////////////////////////////////////////////////////////////////////

#ifdef __linux__
#include <linux/fs.h>
#include <sys/ioctl.h>

uint64_t getDeviceAlign(int fd) {
    return 0;
}

uint64_t getDeviceSize(int fd) {
    uint64_t size = 0;
    if (ioctl(fd, BLKGETSIZE64, &size) == -1) {
        perror("ioctl BLKGETSIZE64");
        return 0;
    }
    return size;
}
#endif

///////////////////////////////////////////////////////////////////////////////

#ifdef __FreeBSD__
#include <sys/ioctl.h>
#include <sys/disk.h>

uint64_t getDeviceAlign(int fd) {
    uint32_t sector_size;
    if (ioctl(fd, DIOCGSECTORSIZE, &sector_size) == 0) {
        return (uint64_t)sector_size;
    }

    uint64_t stripe_size;
    if (ioctl(fd, DIOCGSTRIPESIZE, &stripe_size) == 0) {
        return stripe_size;
    }
    return 0;
}

uint64_t getDeviceSize(int fd) {
    off_t mediasize = 0;
    if (ioctl(fd, DIOCGMEDIASIZE, &mediasize) == -1) {
        perror("ioctl DIOCGMEDIASIZE");
        return 0;
    }
    return (uint64_t)mediasize;
}
#endif

///////////////////////////////////////////////////////////////////////////////

uint64_t getFileOrDeviceSize(int fd) {
    struct stat st;
    uint64_t size = 0; // Using 0 as error indicator
    
    // Use fstat() to get file status with the open file descriptor
    if (fstat(fd, &st) == 0) {
        if (S_ISREG(st.st_mode)) {
            // It's a regular file
            size = (uint64_t)st.st_size;
        } else {
            return getDeviceSize(fd);
        }
    } else {
        perror("Error getting file status");
        return 0; // Return 0 to indicate error
    }

    return size;
}

