#pragma once

#include <cstdint>

struct MemoryInfo {
    uint64_t total_gb;
    uint64_t used_gb;
    uint64_t available_gb;
    double usage_percent;
    uint64_t swap_total_gb;
    uint64_t swap_used_gb;
    uint64_t swap_free_gb;
    double swap_percent;
};

class MemoryMonitor {
public:
    MemoryInfo getInfo();
};
