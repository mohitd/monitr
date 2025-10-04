#include <fstream>
#include <iomanip>
#include <iostream>

#include "framework.hpp"

class RamMonitor : public Monitor {
public:
    void print() override {
        const RamInfo ram_info = get_ram_usage();

        std::cout << std::left << std::setw(12) << "RAM Usage: " << std::fixed
                  << std::setprecision(1) << ram_info.used_gb << " / "
                  << ram_info.total_gb << " GB (" << ram_info.percentage
                  << " %)\n";
    }

private:
    struct RamInfo {
        double total_gb{};
        double used_gb{};
        double percentage{};
    };

    RamInfo get_ram_usage() {
        std::ifstream meminfo_file("/proc/meminfo");
        std::string line;
        long mem_total{};
        long mem_available{};

        RamInfo info;
        if (!meminfo_file.is_open()) {
            return info;
        }

        while (std::getline(meminfo_file, line)) {
            std::stringstream ss(line);
            std::string key;
            long value;
            ss >> key >> value;
            if (key == "MemTotal:") {
                mem_total = value;
            } else if (key == "MemAvailable:") {
                mem_available = value;
            }
        }

        if (mem_total > 0 && mem_available > 0) {
            const long mem_used = mem_total - mem_available;
            static constexpr double KB_TO_GB = 1.0 / (1024.0 * 1024.0);
            info.total_gb = mem_total * KB_TO_GB;
            info.used_gb = mem_used * KB_TO_GB;
            info.percentage = static_cast<double>(mem_used) / mem_total * 100.0;
        }
        return info;
    }
};

EXPORT_MONITOR(RamMonitor);
