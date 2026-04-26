#pragma once
#include <iostream>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "types.h"

class MmapReader {
private:
    int fd;
    size_t file_size;
    TickEvent* data;
    size_t total_ticks;
    size_t current_index;

public:
    MmapReader(const std::string& filepath) : current_index(0) {
        fd = open(filepath.c_str(), O_RDONLY);
        if (fd == -1) throw std::runtime_error("Failed to open binary file");

        struct stat sb;
        if (fstat(fd, &sb) == -1) throw std::runtime_error("Failed to get file stats");
        file_size = sb.st_size;

        data = static_cast<TickEvent*>(mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, fd, 0));
        if (data == MAP_FAILED) throw std::runtime_error("mmap failed");

        total_ticks = file_size / sizeof(TickEvent);
    }

    ~MmapReader() {
        if (data != MAP_FAILED) munmap(data, file_size);
        if (fd != -1) close(fd);
    }

    bool read_next(TickEvent& tick) {
        if (current_index >= total_ticks) return false; // EOF
        tick = data[current_index++];
        return true;
    }
};