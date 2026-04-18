#include "monitor/system_info.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <utmp.h>
#include <time.h>
#include <unistd.h>

SystemInfoGetter::SystemInfoGetter() {}

std::string getUptimeString(uint64_t uptime_sec) {
    uint64_t days = uptime_sec / 86400;
    uint64_t hours = (uptime_sec % 86400) / 3600;
    uint64_t mins = (uptime_sec % 3600) / 60;
    
    std::ostringstream oss;
    if (days > 0) oss << days << "d ";
    if (hours > 0 || days > 0) oss << hours << "h ";
    oss << mins << "m";
    return oss.str();
}

std::string SystemInfoGetter::getUptime() {
    std::ifstream uptime_file("/proc/uptime");
    if (!uptime_file.is_open()) return "unknown";
    
    double uptime;
    uptime_file >> uptime;
    return getUptimeString(static_cast<uint64_t>(uptime));
}

SystemInfo SystemInfoGetter::getInfo() {
    SystemInfo info;
    
    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0) {
        info.hostname = hostname;
    }
    
    std::ifstream os_release("/etc/os-release");
    std::string line;
    while (std::getline(os_release, line)) {
        if (line.find("PRETTY_NAME=") == 0) {
            info.os_name = line.substr(12);
            if (info.os_name.front() == '"') info.os_name.erase(0, 1);
            if (info.os_name.back() == '"') info.os_name.pop_back();
            break;
        }
    }
    
    std::ifstream version("/proc/version");
    if (std::getline(version, line)) {
        std::istringstream iss(line);
        std::string dummy;
        iss >> dummy >> dummy >> info.kernel_version;
    }
    
    info.uptime = getUptime();
    
    std::ifstream cpuinfo("/proc/cpuinfo");
    while (std::getline(cpuinfo, line)) {
        if (line.find("model name") == 0) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                info.cpu_model = line.substr(colon + 2);
            }
            break;
        }
    }
    
    return info;
}
