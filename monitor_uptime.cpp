#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

#include "framework.hpp"

class UptimeMonitor : public Monitor {
public:
    void print() override {
        std::cout << std::left << std::setw(12) << "Uptime: " << uptime()
                  << "\n\n";
    }

private:
    std::string uptime() {
        std::ifstream uptime_file("/proc/uptime");
        double uptime_seconds_val = 0.0;
        if (!uptime_file.is_open()) {
            return "N/A";
        }
        uptime_file >> uptime_seconds_val;

        using namespace std::chrono;
        seconds total_seconds(static_cast<long>(uptime_seconds_val));

        const auto d = duration_cast<days>(total_seconds);
        total_seconds -= d;
        const auto h = duration_cast<hours>(total_seconds);
        total_seconds -= h;
        auto m = duration_cast<minutes>(total_seconds);
        total_seconds -= m;
        auto s = total_seconds;

        std::stringstream ss;
        ss << d.count() << "d " << h.count() << "h " << m.count() << "m "
           << s.count() << "s";
        return ss.str();
    }
};

EXPORT_MONITOR(UptimeMonitor);
