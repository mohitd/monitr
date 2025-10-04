#include <fstream>
#include <iomanip>
#include <iostream>

#include "framework.hpp"

class CpuMonitor : public Monitor {
public:
    void print() override {
        const CpuTimes current_times = read_cpu_times();
        const double cpu_usage
                = calculate_cpu_usage(prev_times_, current_times);
        std::cout << std::left << std::setw(12) << "CPU Usage: ";
        if (is_first_loop_) {
            std::cout << "Calculating...\n";
            is_first_loop_ = false;
        } else {
            std::cout << std::fixed << std::setprecision(1) << cpu_usage
                      << " %\n";
        }
        prev_times_ = current_times;
    }

private:
    struct CpuTimes {
        long long user{};  // Time spent in user mode.
        long long nice{};  // Time spent in user mode with low priority (nice).
        long long system{};   // Time spent in system mode.
        long long idle{};     // Time spent in the idle task.
        long long iowait{};   // Time waiting for I/O to complete.
        long long irq{};      // Time servicing interrupts.
        long long softirq{};  // Time servicing softirqs.
        long long steal{};    // Stolen time
    };

    CpuTimes prev_times_{};
    bool is_first_loop_{true};

    CpuTimes read_cpu_times() {
        CpuTimes times{};
        std::ifstream stat_file("/proc/stat");
        if (!stat_file.is_open()) {
            return times;
        }

        std::string line;
        std::getline(stat_file, line);
        std::string cpu_label;
        std::stringstream ss(line);
        ss >> cpu_label >> times.user >> times.nice >> times.system
                >> times.idle >> times.iowait >> times.irq >> times.softirq
                >> times.steal;
        return times;
    }

    double calculate_cpu_usage(const CpuTimes& prev, const CpuTimes& current) {
        const long long prev_idle = prev.idle + prev.iowait;
        const long long idle = current.idle + current.iowait;

        const long long prev_non_idle = prev.user + prev.nice + prev.system
                                        + prev.irq + prev.softirq + prev.steal;
        const long long non_idle = current.user + current.nice + current.system
                                   + current.irq + current.softirq
                                   + current.steal;

        const long long prev_total = prev_idle + prev_non_idle;
        const long long total = idle + non_idle;

        const long long total_d = total - prev_total;
        const long long idle_d = idle - prev_idle;

        if (total_d == 0) {
            return 0.0;
        }

        // multiply by 100 since these are in 1/100s of Hz
        return static_cast<double>(total_d - idle_d) / total_d * 100.0;
    }
};

EXPORT_MONITOR(CpuMonitor);
