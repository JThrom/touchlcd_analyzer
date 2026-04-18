#pragma once

#include <string>
#include <vector>
#include <cstdint>

struct DiskInfo {
    std::string device;
    std::string mount_point;
    uint64_t total_gb;
    uint64_t used_gb;
    uint64_t available_gb;
    double usage_percent;
    uint64_t read_bytes_sec;
    uint64_t write_bytes_sec;
};

class DiskMonitor {
public:
    DiskMonitor();
    
    std::vector<DiskInfo> getInfo();
    
private:
    uint64_t prev_read_total;
    uint64_t prev_write_total;
    uint64_t prev_time;
};

class NetworkMonitor {
public:
    NetworkMonitor();
    
    struct NetInterface {
        std::string name;
        uint64_t rx_bytes;
        uint64_t tx_bytes;
        uint64_t rx_speed;
        uint64_t tx_speed;
    };
    
    std::vector<NetInterface> getInfo();
    
private:
    std::vector<uint64_t> prev_rx;
    std::vector<uint64_t> prev_tx;
    std::vector<uint64_t> prev_time;
    std::vector<std::string> interfaces;
};
