#pragma once

#include <string>
#include <vector>
#include <cstdint>

struct CPUInfo {
    double usage_percent;
    std::vector<double> core_usages;
    double temperature;
    uint64_t frequency;
    uint64_t frequency_min;
    uint64_t frequency_max;
    double power;
    int core_count;
};

class CPUMonitor {
public:
    CPUMonitor();
    ~CPUMonitor();
    
    CPUInfo getInfo();
    void update();
    
private:
    void readUsage();
    void readFrequency();
    void readTemperature();
    void readPower();
    
    double temperature;
    uint64_t frequency;
    uint64_t frequency_min;
    uint64_t frequency_max;
    double power;
    double usage_percent;
    int core_count;
    std::vector<double> core_usages;
    std::vector<uint64_t> prev_cpu_times;
    std::vector<uint64_t> prev_idle_times;
    bool initialized;
};
