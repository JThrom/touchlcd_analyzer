#pragma once

#include <string>
#include <cstdint>

struct SystemInfo {
    std::string hostname;
    std::string os_name;
    std::string kernel_version;
    std::string uptime;
    std::string cpu_model;
};

std::string getUptimeString(uint64_t uptime_sec);

class SystemInfoGetter {
public:
    SystemInfoGetter();
    
    SystemInfo getInfo();
    
private:
    std::string getUptime();
};
