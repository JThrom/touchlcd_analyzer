#include "monitor/memory_monitor.h"
#include <fstream>
#include <sstream>

MemoryInfo MemoryMonitor::getInfo() {
    MemoryInfo info = {};
    
    std::ifstream meminfo("/proc/meminfo");
    std::string line;
    uint64_t mem_total = 0, mem_available = 0, mem_free = 0, buffers = 0, cached = 0, swap_total = 0, swap_free = 0;
    
    while (std::getline(meminfo, line)) {
        std::istringstream iss(line);
        std::string key;
        uint64_t value;
        iss >> key >> value;
        
        if (key == "MemTotal:") mem_total = value;
        else if (key == "MemAvailable:") mem_available = value;
        else if (key == "MemFree:") mem_free = value;
        else if (key == "Buffers:") buffers = value;
        else if (key == "Cached:") cached = value;
        else if (key == "SwapTotal:") swap_total = value;
        else if (key == "SwapFree:") swap_free = value;
    }
    
    if (mem_available == 0) {
        mem_available = mem_free + buffers + cached;
    }
    
    uint64_t mem_used = mem_total - mem_available;
    
    info.total_gb = mem_total / 1024 / 1024;
    info.used_gb = mem_used / 1024 / 1024;
    info.available_gb = mem_available / 1024 / 1024;
    info.usage_percent = mem_total > 0 ? (100.0 * mem_used / mem_total) : 0;
    
    info.swap_total_gb = swap_total / 1024 / 1024;
    info.swap_free_gb = swap_free / 1024 / 1024;
    info.swap_used_gb = info.swap_total_gb - info.swap_free_gb;
    info.swap_percent = swap_total > 0 ? (100.0 * info.swap_used_gb / info.swap_total_gb) : 0;
    
    return info;
}
