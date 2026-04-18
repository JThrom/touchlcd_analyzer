#include "monitor/cpu_monitor.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <unistd.h>
#include <sys/resource.h>
#include <sensors/sensors.h>

CPUMonitor::CPUMonitor() : initialized(false), temperature(0), frequency(0), frequency_min(0), frequency_max(0), power(0), usage_percent(0), core_count(0) {
    sensors_init(nullptr);
    
    core_count = sysconf(_SC_NPROCESSORS_ONLN);
    if (core_count <= 0) core_count = 8;
    
    core_usages.resize(core_count, 0);
    prev_cpu_times.resize(core_count + 1, 0);
    prev_idle_times.resize(core_count + 1, 0);
}

CPUMonitor::~CPUMonitor() {
    sensors_cleanup();
}

void CPUMonitor::readUsage() {
    std::ifstream stat_file("/proc/stat");
    std::string line;
    
    std::getline(stat_file, line);
    std::istringstream iss(line);
    std::string cpu_label;
    iss >> cpu_label;
    
    uint64_t user, nice, system, idle, iowait, irq, softirq;
    iss >> user >> nice >> system >> idle >> iowait >> irq >> softirq;
    
    uint64_t total = user + nice + system + idle + iowait + irq + softirq;
    uint64_t idle_time = idle + iowait;
    
    if (initialized) {
        uint64_t total_diff = total - prev_cpu_times[0];
        uint64_t idle_diff = idle_time - prev_idle_times[0];
        if (total_diff > 0) {
            usage_percent = 100.0 * (1.0 - static_cast<double>(idle_diff) / total_diff);
        }
    }
    
    prev_cpu_times[0] = total;
    prev_idle_times[0] = idle_time;
    
    int core_idx = 0;
    while (std::getline(stat_file, line)) {
        if (line.size() < 4 || line.substr(0, 3) != "cpu") break;
        if (line[3] >= '0' && line[3] <= '9') {
        } else {
            continue;
        }
        
        std::istringstream core_iss(line);
        std::string core_name;
        core_iss >> core_name;
        
        uint64_t u, n, s, i, iw, ir, sr;
        core_iss >> u >> n >> s >> i >> iw >> ir >> sr;
        
        uint64_t t = u + n + s + i + iw + ir + sr;
        uint64_t id = i + iw;
        
        if (initialized && core_idx + 1 < static_cast<int>(prev_cpu_times.size())) {
            uint64_t td = t - prev_cpu_times[core_idx + 1];
            uint64_t idd = id - prev_idle_times[core_idx + 1];
            if (td > 0 && idd <= td) {
                core_usages[core_idx] = 100.0 * (1.0 - static_cast<double>(idd) / td);
            } else {
                core_usages[core_idx] = 0.0;
            }
        }
        
        if (core_idx + 1 < static_cast<int>(prev_cpu_times.size())) {
            prev_cpu_times[core_idx + 1] = t;
            prev_idle_times[core_idx + 1] = id;
        }
        core_idx++;
    }
    
    initialized = true;
}

void CPUMonitor::readFrequency() {
    std::ifstream freq_file("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq");
    if (freq_file.is_open()) {
        uint64_t freq;
        freq_file >> freq;
        frequency = freq;
    }
    
    std::ifstream min_freq_file("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_min_freq");
    if (min_freq_file.is_open()) {
        min_freq_file >> frequency_min;
    }
    
    std::ifstream max_freq_file("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq");
    if (max_freq_file.is_open()) {
        max_freq_file >> frequency_max;
    }
}

void CPUMonitor::readTemperature() {
    double temp = 0;
    
    sensors_chip_name const* chip_names = nullptr;
    int chip_nr = 0;
    while ((chip_names = sensors_get_detected_chips(0, &chip_nr)) != nullptr) {
        int feat_nr = 0;
        sensors_feature const* feat;
        while ((feat = sensors_get_features(chip_names, &feat_nr)) != nullptr) {
            if (feat->type == SENSORS_FEATURE_TEMP) {
                sensors_subfeature const* subfeat = sensors_get_subfeature(chip_names, feat, SENSORS_SUBFEATURE_TEMP_INPUT);
                if (subfeat) {
                    double value;
                    if (sensors_get_value(chip_names, subfeat->number, &value) == 0) {
                        if (value > temp) {
                            temp = value;
                        }
                    }
                }
            }
        }
    }
    
    temperature = temp;
}

void CPUMonitor::readPower() {
    power = 0;
    
    sensors_chip_name const* chip_names = nullptr;
    int chip_nr = 0;
    while ((chip_names = sensors_get_detected_chips(0, &chip_nr)) != nullptr) {
        int feat_nr = 0;
        sensors_feature const* feat;
        while ((feat = sensors_get_features(chip_names, &feat_nr)) != nullptr) {
            if (feat->type == SENSORS_FEATURE_POWER) {
                sensors_subfeature const* subfeat = sensors_get_subfeature(chip_names, feat, SENSORS_SUBFEATURE_POWER_INPUT);
                if (subfeat) {
                    double value;
                    if (sensors_get_value(chip_names, subfeat->number, &value) == 0) {
                        power += value / 1000000.0;
                    }
                }
            }
        }
    }
}

CPUInfo CPUMonitor::getInfo() {
    update();
    CPUInfo info;
    info.usage_percent = usage_percent;
    info.core_usages = core_usages;
    info.temperature = temperature;
    info.frequency = frequency;
    info.frequency_min = frequency_min;
    info.frequency_max = frequency_max;
    info.power = power;
    info.core_count = core_count > 0 ? core_count : sysconf(_SC_NPROCESSORS_ONLN);
    return info;
}

void CPUMonitor::update() {
    readUsage();
    readFrequency();
    readTemperature();
    readPower();
}
