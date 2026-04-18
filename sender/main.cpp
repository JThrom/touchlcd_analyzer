#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include <csignal>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <sys/vfs.h>

volatile sig_atomic_t running = 1;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

int openSerial(const char* port) {
    int fd = open(port, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        return -1;
    }
    
    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        close(fd);
        return -1;
    }
    
    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);
    
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 5;
    
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;
    
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        close(fd);
        return -1;
    }
    
    sleep(1);
    
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    
    char buf[256];
    while (true) {
        ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n <= 0) {
            break;
        }
    }
    
    return fd;
}

float readTemp(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return 0;
    
    int temp_milli;
    file >> temp_milli;
    return temp_milli / 1000.0f;
}

float readCpuUsage() {
    static long prev_idle = 0, prev_total = 0;
    
    std::ifstream stat("/proc/stat");
    if (!stat.is_open()) return 0;
    
    std::string line;
    std::getline(stat, line);
    
    long user, nice, system, idle, iowait, irq, softirq;
    std::istringstream iss(line);
    std::string cpu;
    iss >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq;
    
    long total = user + nice + system + idle + iowait + irq + softirq;
    long idle_time = idle + iowait;
    
    if (prev_total == 0) {
        prev_idle = idle_time;
        prev_total = total;
        return 0;
    }
    
    long total_diff = total - prev_total;
    long idle_diff = idle_time - prev_idle;
    
    prev_idle = idle_time;
    prev_total = total;
    
    if (total_diff == 0) return 0;
    
    return 100.0f * (1.0f - (float)idle_diff / total_diff);
}

void readCoreUsages(float* cores, int count) {
    static long prev_idle[8] = {0};
    static long prev_total[8] = {0};
    static bool initialized = false;
    
    std::ifstream stat("/proc/stat");
    if (!stat.is_open()) return;
    
    std::string line;
    std::getline(stat, line);
    
    int idx = 0;
    while (std::getline(stat, line) && idx < count) {
        if (line.size() < 4) continue;
        
        int coreIdx = -1;
        if (line.size() >= 4 && line[0] == 'c' && line[1] == 'p' && line[2] == 'u') {
            if (line[3] >= '0' && line[3] <= '7') {
                coreIdx = line[3] - '0';
            }
        }
        if (coreIdx < 0) break;
        
        std::istringstream iss(line);
        std::string cpu;
        long user, nice, system, idle, iowait, irq, softirq;
        iss >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq;
        
        long total = user + nice + system + idle + iowait + irq + softirq;
        long idle_time = idle + iowait;
        
        if (!initialized || prev_total[coreIdx] == 0) {
            prev_idle[coreIdx] = idle_time;
            prev_total[coreIdx] = total;
            cores[coreIdx] = 0;
        } else {
            long total_diff = total - prev_total[coreIdx];
            long idle_diff = idle_time - prev_idle[coreIdx];
            prev_idle[coreIdx] = idle_time;
            prev_total[coreIdx] = total;
            
            if (total_diff > 0) {
                cores[coreIdx] = 100.0f * (1.0f - (float)idle_diff / total_diff);
            }
        }
        idx++;
    }
    initialized = true;
}

float readGpuTemp() {
    return readTemp("/sys/class/thermal/thermal_zone5/temp");
}

float readGpuUsage() {
    static float prev_usage = 0;
    static bool init = false;
    
    std::ifstream freq_file("/sys/devices/platform/fb000000.gpu-panthor/devfreq/fb000000.gpu-panthor/cur_freq");
    std::ifstream max_file("/sys/devices/platform/fb000000.gpu-panthor/devfreq/fb000000.gpu-panthor/max_freq");
    std::ifstream min_file("/sys/devices/platform/fb000000.gpu-panthor/devfreq/fb000000.gpu-panthor/min_freq");
    
    if (!freq_file.is_open() || !max_file.is_open()) return 0;
    
    long cur_freq, max_freq, min_freq;
    freq_file >> cur_freq;
    max_file >> max_freq;
    min_file >> min_freq;
    
    if (cur_freq <= 0 || max_freq <= 0 || max_freq == min_freq) return 0;
    
    float usage = 100.0f * (float)(cur_freq - min_freq) / (float)(max_freq - min_freq);
    
    if (!init) {
        prev_usage = usage;
        init = true;
        return 0;
    }
    
    float diff = usage - prev_usage;
    if (diff < 0) diff = -diff;
    if (diff > 30) {
        prev_usage = usage;
    } else {
        usage = prev_usage;
    }
    
    return usage;
}

float readNpuTemp() {
    return readTemp("/sys/class/thermal/thermal_zone6/temp");
}

float readMemUsage() {
    std::ifstream file("/proc/meminfo");
    if (!file.is_open()) return 0;
    
    long memTotal = 0, memAvailable = 0;
    std::string line;
    
    while (std::getline(file, line)) {
        if (line.find("MemTotal:") != std::string::npos) {
            std::istringstream iss(line);
            std::string label;
            long kb;
            iss >> label >> kb;
            memTotal = kb * 1024;
        } else if (line.find("MemAvailable:") != std::string::npos) {
            std::istringstream iss(line);
            std::string label;
            long kb;
            iss >> label >> kb;
            memAvailable = kb * 1024;
        }
    }
    
    if (memTotal <= 0) return 0;
    return 100.0f * (float)(memTotal - memAvailable) / (float)memTotal;
}

float readSwapUsage() {
    std::ifstream file("/proc/meminfo");
    if (!file.is_open()) return 0;
    
    long swapTotal = 0, swapFree = 0;
    std::string line;
    
    while (std::getline(file, line)) {
        if (line.find("SwapTotal:") != std::string::npos) {
            std::istringstream iss(line);
            std::string label;
            long kb;
            iss >> label >> kb;
            swapTotal = kb * 1024;
        } else if (line.find("SwapFree:") != std::string::npos) {
            std::istringstream iss(line);
            std::string label;
            long kb;
            iss >> label >> kb;
            swapFree = kb * 1024;
        }
    }
    
    if (swapTotal <= 0) return 0;
    return 100.0f * (float)(swapTotal - swapFree) / (float)swapTotal;
}

float readDiskUsage() {
    struct statfs stat;
    if (statfs("/", &stat) != 0) return 0;
    
    long total = stat.f_blocks * stat.f_frsize;
    long free = stat.f_bfree * stat.f_frsize;
    
    if (total <= 0) return 0;
    return 100.0f * (float)(total - free) / (float)total;
}

int main(int argc, char* argv[]) {
    const char* serialPort = "/dev/ttyACM0";
    
    int opt;
    while ((opt = getopt(argc, argv, "p:")) != -1) {
        switch (opt) {
            case 'p':
                serialPort = optarg;
                break;
            default:
                std::cout << "Usage: " << argv[0] << " [-p serial_port]" << std::endl;
                return 1;
        }
    }
    
    std::cout << "Opening " << serialPort << std::endl;
    int serialFd = openSerial(serialPort);
    if (serialFd < 0) {
        std::cerr << "Error: " << strerror(errno) << std::endl;
        return 1;
    }
    std::cout << "OK fd=" << serialFd << std::endl;
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::cout << "Starting system monitor sender..." << std::endl;
    std::cout << "Sending to: " << serialPort << std::endl;
    
    readCpuUsage();
    usleep(200000);
    
    while (running) {
        float cpuUsage = readCpuUsage();
        float cpuTemp = readTemp("/sys/class/thermal/thermal_zone0/temp");
        float gpuTemp = readGpuTemp();
        float gpuUsage = readGpuUsage();
        float npuTemp = readNpuTemp();
        float memUsage = readMemUsage();
        float swapUsage = readSwapUsage();
        float diskUsage = readDiskUsage();
        float coreUsages[8] = {0};
        readCoreUsages(coreUsages, 8);
        
        std::string data;
        data = "CPU:" + std::to_string(cpuUsage) + "," + std::to_string(cpuTemp) + "\n";
        for (int i = 0; i < 8; i++) {
            data += "C" + std::to_string(i) + ":" + std::to_string((int)(coreUsages[i] + 0.5)) + "\n";
        }
        data += "GPU0:" + std::to_string((int)(gpuUsage + 0.5)) + "," + std::to_string(gpuTemp) + "\n";
        data += "NPU0:0," + std::to_string(npuTemp) + "\n";
        data += "MEM:" + std::to_string((int)(memUsage + 0.5)) + "," + std::to_string((int)(swapUsage + 0.5)) + "," + std::to_string((int)(diskUsage + 0.5)) + "\n";
        data += "---\n";
        
        tcflush(serialFd, TCOFLUSH);
        usleep(10000);
        tcflush(serialFd, TCIFLUSH);
        
        ssize_t written = write(serialFd, data.c_str(), data.size());
        if (written > 0) {
            std::cout << "OK" << std::endl;
        }
        
        tcflush(serialFd, TCOFLUSH);
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    close(serialFd);
    return 0;
}