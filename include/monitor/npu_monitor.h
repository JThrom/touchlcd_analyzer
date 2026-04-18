#pragma once

#include <string>
#include <vector>

enum class NPUType { Unknown, IntelMovidius, AMDXDNA, Qualcomm, Huawei, Generic };

struct NPUInfo {
    NPUType type;
    std::string name;
    double temperature;
    double usage_percent;
    double frequency_mhz;
    double memory_used_mb;
    double memory_total_mb;
    bool available;
};

class NPUMonitor {
public:
    NPUMonitor();
    ~NPUMonitor();
    
    std::vector<NPUInfo> getNPU();
    void update();
    
private:
    void detectNPU();
    void readIntelMovidius();
    void readAMDXDNA();
    void readGenericNPU();
    
    std::vector<NPUInfo> npus;
    bool intel_movidius_available;
    bool amd_xdna_available;
};
