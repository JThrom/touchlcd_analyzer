#include "monitor/npu_monitor.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <dirent.h>

NPUMonitor::NPUMonitor() : intel_movidius_available(false), amd_xdna_available(false) {
    detectNPU();
}

NPUMonitor::~NPUMonitor() {}

void NPUMonitor::detectNPU() {
    npus.clear();
    
    std::ifstream test_vaccel("/dev/vaccel");
    if (test_vaccel.good()) {
        intel_movidius_available = true;
    }
    
    DIR* amdxdna_dir = opendir("/sys/class/accel/accel*");
    if (amdxdna_dir) {
        amd_xdna_available = true;
        closedir(amdxdna_dir);
    }
    
    std::ifstream test_rknpu("/dev/rknpu_dev");
    if (test_rknpu.good()) {
        NPUInfo npu;
        npu.type = NPUType::Generic;
        npu.name = "Rockchip NPU";
        npu.temperature = 0;
        npu.usage_percent = 0;
        npu.memory_used_mb = 0;
        npu.memory_total_mb = 0;
        npu.available = true;
        npus.push_back(npu);
    }
    
    DIR* npu_bus_dir = opendir("/sys/bus/platform/devices/");
    if (npu_bus_dir) {
        struct dirent* entry;
        while ((entry = readdir(npu_bus_dir)) != nullptr) {
            std::string name = entry->d_name;
            if (name.find("npu") != std::string::npos || name.find("3588") != std::string::npos) {
                bool found = false;
                for (auto& npu : npus) {
                    if (npu.name == "Rockchip NPU") {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    NPUInfo npu;
                    npu.type = NPUType::Generic;
                    npu.name = "Rockchip NPU";
                    npu.temperature = 0;
                    npu.usage_percent = 0;
                    npu.memory_used_mb = 0;
                    npu.memory_total_mb = 0;
                    npu.available = true;
                    npus.push_back(npu);
                }
            }
        }
        closedir(npu_bus_dir);
    }
    
    DIR* accel_dir = opendir("/sys/class/accel");
    if (accel_dir) {
        struct dirent* entry;
        while ((entry = readdir(accel_dir)) != nullptr) {
            if (entry->d_name[0] == '.') continue;
            
            std::string path = std::string("/sys/class/accel/") + entry->d_name;
            std::string uevent_path = path + "/device/uevent";
            
            std::ifstream uevent(uevent_path);
            if (uevent.is_open()) {
                std::string line;
                bool is_npu = false;
                while (std::getline(uevent, line)) {
                    if (line.find("DRIVER=") != std::string::npos) {
                        if (line.find("amdxdna-npu") != std::string::npos ||
                            line.find("vsc") != std::string::npos ||
                            line.find("mxpu") != std::string::npos) {
                            is_npu = true;
                        }
                    }
                }
                if (is_npu) {
                    NPUInfo npu;
                    npu.type = NPUType::Generic;
                    npu.name = entry->d_name;
                    npu.temperature = 0;
                    npu.usage_percent = 0;
                    npu.memory_used_mb = 0;
                    npu.memory_total_mb = 0;
                    npu.available = true;
                    npus.push_back(npu);
                }
            }
        }
        closedir(accel_dir);
    }
    
    std::ifstream vaapi("/dev/accel/accel0");
    if (vaapi.good() && npus.empty()) {
        NPUInfo npu;
        npu.type = NPUType::Generic;
        npu.name = "NPU (ACCEL)";
        npu.temperature = 0;
        npu.usage_percent = 0;
        npu.memory_used_mb = 0;
        npu.memory_total_mb = 0;
        npu.available = true;
        npus.push_back(npu);
    }
    
    if (intel_movidius_available && npus.empty()) {
        NPUInfo npu;
        npu.type = NPUType::IntelMovidius;
        npu.name = "Intel Movidius";
        npu.temperature = 0;
        npu.usage_percent = 0;
        npu.memory_used_mb = 0;
        npu.memory_total_mb = 0;
        npu.available = true;
        npus.push_back(npu);
    }
    
    if (amd_xdna_available && npus.empty()) {
        NPUInfo npu;
        npu.type = NPUType::AMDXDNA;
        npu.name = "AMD XDNA NPU";
        npu.temperature = 0;
        npu.usage_percent = 0;
        npu.memory_used_mb = 0;
        npu.memory_total_mb = 0;
        npu.available = true;
        npus.push_back(npu);
    }
    
    if (npus.empty()) {
        NPUInfo dummy;
        dummy.type = NPUType::Unknown;
        dummy.name = "No NPU detected";
        dummy.available = false;
        npus.push_back(dummy);
    }
}

void NPUMonitor::readIntelMovidius() {
    for (auto& npu : npus) {
        if (npu.type != NPUType::IntelMovidius) continue;
        
        std::ifstream temp_file("/sys/class/movidius-ncs/movidius-ncs-0/device/temperature");
        if (temp_file.is_open()) {
            double temp;
            temp_file >> temp;
            npu.temperature = temp / 1000.0;
        }
        
        std::ifstream util_file("/sys/class/movidius-ncs/movidius-ncs-0/device/utilization");
        if (util_file.is_open()) {
            double util;
            util_file >> util;
            npu.usage_percent = util;
        }
    }
}

void NPUMonitor::readAMDXDNA() {
    for (auto& npu : npus) {
        if (npu.type != NPUType::AMDXDNA && npu.type != NPUType::Generic) continue;
        
        FILE* pipe = popen("xrt-smi --new temperature 2>/dev/null | grep 'GPU' | awk '{print $2}'", "r");
        if (pipe) {
            char buffer[64];
            if (fgets(buffer, sizeof(buffer), pipe)) {
                npu.temperature = atof(buffer);
            }
            pclose(pipe);
        }
        
        pipe = popen("xrt-smi --new utilization --raw 2>/dev/null | grep 'NPU' | awk '{print $3}'", "r");
        if (pipe) {
            char buffer[64];
            if (fgets(buffer, sizeof(buffer), pipe)) {
                npu.usage_percent = atof(buffer);
            }
            pclose(pipe);
        }
        
        pipe = popen("xrt-smi --new mem 2>/dev/null | grep 'NPU' | awk '{print $3}'", "r");
        if (pipe) {
            char buffer[64];
            if (fgets(buffer, sizeof(buffer), pipe)) {
                npu.memory_used_mb = atof(buffer);
            }
            pclose(pipe);
        }
    }
}

void NPUMonitor::readGenericNPU() {
    for (auto& npu : npus) {
        if (npu.type != NPUType::Generic) continue;
        
        std::string base_path = "/sys/class/accel/" + npu.name;
        
        std::vector<std::string> temp_paths = {
            base_path + "/device/hwmon/hwmon*/temp1_input",
            base_path + "/hwmon/hwmon*/temp1_input",
            base_path + "/temp1_input"
        };
        
        for (const auto& path : temp_paths) {
            std::ifstream temp_file(path);
            if (temp_file.is_open()) {
                double temp;
                temp_file >> temp;
                npu.temperature = temp / 1000.0;
                break;
            }
        }
        
        std::vector<std::string> util_paths = {
            base_path + "/device/utilization",
            base_path + "/utilization"
        };
        
        for (const auto& path : util_paths) {
            std::ifstream util_file(path);
            if (util_file.is_open()) {
                double util;
                util_file >> util;
                npu.usage_percent = util;
                break;
            }
        }
        
        std::vector<std::string> mem_paths = {
            base_path + "/device/memory_used",
            base_path + "/memory_used"
        };
        
        for (const auto& path : mem_paths) {
            std::ifstream mem_file(path);
            if (mem_file.is_open()) {
                double mem;
                mem_file >> mem;
                npu.memory_used_mb = mem / (1024.0 * 1024.0);
                break;
            }
        }
        
        if (npu.name.find("Rockchip") != std::string::npos) {
            std::ifstream freq_file("/sys/bus/platform/devices/fdab0000.npu/devfreq/fdab0000.npu/cur_freq");
            if (freq_file.is_open()) {
                uint64_t freq;
                freq_file >> freq;
                npu.frequency_mhz = freq / 1000000.0;
            }
            
            for (int i = 0; i <= 6; i++) {
                std::string tz = "/sys/class/thermal/thermal_zone" + std::to_string(i) + "/temp";
                std::ifstream temp_file(tz);
                if (temp_file.is_open()) {
                    double temp;
                    temp_file >> temp;
                    if (temp > 0 && (npu.temperature == 0 || temp < npu.temperature + 10000)) {
                        if (temp < 100000) {
                            npu.temperature = temp / 1000.0;
                        }
                    }
                }
            }
        }
    }
}

std::vector<NPUInfo> NPUMonitor::getNPU() {
    update();
    return npus;
}

void NPUMonitor::update() {
    readIntelMovidius();
    readAMDXDNA();
    readGenericNPU();
}
