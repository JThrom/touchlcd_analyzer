#include "monitor/disk_network_monitor.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <dirent.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/statvfs.h>

DiskMonitor::DiskMonitor() : prev_read_total(0), prev_write_total(0), prev_time(0) {}

uint64_t getCurrentTimeMs() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

std::vector<DiskInfo> DiskMonitor::getInfo() {
    std::vector<DiskInfo> disks;
    
    std::ifstream stat_file("/proc/diskstats");
    std::string line;
    uint64_t total_read = 0, total_write = 0;
    
    while (std::getline(stat_file, line)) {
        std::istringstream iss(line);
        std::string device;
        iss >> device >> device >> device;
        
        if (device.find("sd") == 0 || device.find("nvme") == 0 || device.find("vd") == 0) {
            uint64_t reads_completed, reads_merged, sectors_read, time_reading, writes_completed, writes_merged, sectors_written, time_writing;
            iss >> reads_completed >> reads_merged >> sectors_read >> time_reading >> writes_completed >> writes_merged >> sectors_written >> time_writing;
            
            total_read += sectors_read;
            total_write += sectors_written;
            
            DiskInfo info;
            info.device = device;
            info.read_bytes_sec = 0;
            info.write_bytes_sec = 0;
            
            std::string path = "/sys/block/" + device;
            char real_path[256];
            if (realpath(path.c_str(), real_path)) {
                struct statvfs stat;
                if (statvfs("/", &stat) == 0) {
                    info.total_gb = (stat.f_blocks * stat.f_frsize) / 1024 / 1024 / 1024;
                    info.available_gb = (stat.f_bavail * stat.f_frsize) / 1024 / 1024 / 1024;
                    info.used_gb = info.total_gb - info.available_gb;
                    info.usage_percent = info.total_gb > 0 ? (100.0 * info.used_gb / info.total_gb) : 0;
                }
            }
            
            std::ifstream size_file("/sys/block/" + device + "/size");
            if (size_file.is_open()) {
                uint64_t sectors;
                size_file >> sectors;
                info.total_gb = (sectors * 512) / 1024 / 1024 / 1024;
            }
            
            disks.push_back(info);
        }
    }
    
    uint64_t current_time = getCurrentTimeMs();
    if (prev_time > 0) {
        uint64_t time_diff = current_time - prev_time;
        for (auto& disk : disks) {
            disk.read_bytes_sec = (total_read - prev_read_total) * 512 / time_diff;
            disk.write_bytes_sec = (total_write - prev_write_total) * 512 / time_diff;
        }
    }
    prev_time = current_time;
    prev_read_total = total_read;
    prev_write_total = total_write;
    
    return disks;
}

NetworkMonitor::NetworkMonitor() {}

uint64_t getNetCurrentTimeMs() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

std::vector<NetworkMonitor::NetInterface> NetworkMonitor::getInfo() {
    std::vector<NetInterface> result;
    
    std::ifstream net_file("/proc/net/dev");
    std::string line;
    std::getline(net_file, line);
    std::getline(net_file, line);
    
    std::vector<uint64_t> current_rx;
    std::vector<uint64_t> current_tx;
    std::vector<std::string> current_names;
    uint64_t current_time = getNetCurrentTimeMs();
    
    while (std::getline(net_file, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        
        std::string name = line.substr(0, colon);
        name = name.substr(name.find_first_not_of(' '));
        
        if (name == "lo" || name.substr(0, 4) == "docker" || name.substr(0, 4) == "veth" || name.substr(0, 2) == "br") {
            continue;
        }
        
        std::istringstream iss(line.substr(colon + 1));
        uint64_t rx_bytes, rx_packets, rx_errs, rx_drop, tx_bytes, tx_packets, tx_errs, tx_drop;
        iss >> rx_bytes >> rx_packets >> rx_errs >> rx_drop >> tx_bytes >> tx_packets >> tx_errs >> tx_drop;
        
        current_names.push_back(name);
        current_rx.push_back(rx_bytes);
        current_tx.push_back(tx_bytes);
        
        NetInterface iface;
        iface.name = name;
        iface.rx_bytes = rx_bytes;
        iface.tx_bytes = tx_bytes;
        
        if (!prev_rx.empty()) {
            size_t idx = 0;
            bool found = false;
            for (size_t i = 0; i < interfaces.size(); i++) {
                if (interfaces[i] == name) {
                    idx = i;
                    found = true;
                    break;
                }
            }
            
            if (found && idx < prev_rx.size() && idx < prev_time.size()) {
                uint64_t time_diff = current_time - prev_time[idx];
                if (time_diff > 0) {
                    iface.rx_speed = (rx_bytes - prev_rx[idx]) * 1000 / time_diff;
                    iface.tx_speed = (tx_bytes - prev_tx[idx]) * 1000 / time_diff;
                }
            }
        }
        
        result.push_back(iface);
    }
    
    prev_rx = current_rx;
    prev_tx = current_tx;
    prev_time.resize(current_names.size(), current_time);
    for (size_t i = 0; i < current_names.size(); i++) {
        if (i >= interfaces.size()) {
            interfaces.push_back(current_names[i]);
        } else {
            interfaces[i] = current_names[i];
        }
    }
    if (prev_time.size() < interfaces.size()) {
        prev_time.resize(interfaces.size(), current_time);
    }
    
    return result;
}
