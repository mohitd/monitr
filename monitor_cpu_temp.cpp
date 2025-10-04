#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

#include "framework.hpp"

class CpuTempMonitor : public Monitor {
public:
    void print() override {
        const double cpu_temp = get_cpu_temperature();

        std::cout << std::left << std::setw(12) << "CPU Temp: ";
        std::cout << std::fixed << std::setprecision(1) << cpu_temp << " °C\n";
    }

private:
    double get_cpu_temperature() {
        const std::filesystem::path path
                = "/sys/class/thermal/thermal_zone0/temp";

        if (std::filesystem::exists(path)) {
            std::ifstream temp_file(path);
            if (temp_file.is_open()) {
                double temp;
                temp_file >> temp;
                // The value is typically in millidegrees Celsius
                return temp / 1000.0;
            }
        }
        return -1.0;
    }
};

EXPORT_MONITOR(CpuTempMonitor);
