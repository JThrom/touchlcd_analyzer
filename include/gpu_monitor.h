#pragma once

#include <string>
#include <vector>

enum class GPUType { Unknown, NVIDIA, AMD, Intel, Rockchip };

struct GPUInfo {
    GPUType type;
    std::string name;
    double temperature;
    double usage_percent;
    double frequency_mhz;
    double memory_used_gb;
    double memory_total_gb;
    double power_watts;
    bool available;
};

class GPUMonitor {
public:
    GPUMonitor();
    ~GPUMonitor();
    
    std::vector<GPUInfo> getGPUs();
    void update();
    
private:
    void detectGPUs();
    void readNVIDIA();
    void readAMD();
    void readIntel();
    void readRockchip();
    
    std::vector<GPUInfo> gpus;
    bool nvidia_available;
    bool amd_available;
    bool rockchip_available;
};
