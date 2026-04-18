#pragma once

#include <string>

std::string formatBytes(uint64_t bytes);
std::string formatSpeed(uint64_t bytes_per_sec);
std::string formatPercent(double value);
std::string formatTemp(double temp);
