#include "utils/formatter.h"
#include <sstream>
#include <iomanip>
#include <cmath>

std::string formatBytes(uint64_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_idx = 0;
    double value = static_cast<double>(bytes);
    
    while (value >= 1024 && unit_idx < 4) {
        value /= 1024;
        unit_idx++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(unit_idx > 0 ? 1 : 0) << value << " " << units[unit_idx];
    return oss.str();
}

std::string formatSpeed(uint64_t bytes_per_sec) {
    return formatBytes(bytes_per_sec) + "/s";
}

std::string formatPercent(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value << "%";
    return oss.str();
}

std::string formatTemp(double temp) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0) << temp << "°C";
    return oss.str();
}
