#include <algorithm>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>

class Monitor {
public:
    virtual ~Monitor() = default;
    virtual void print() = 0;
};

using MonitorFactory = std::function<std::unique_ptr<Monitor>()>;

inline std::vector<MonitorFactory>& getMonitorFactoryRegistry() {
    static std::vector<MonitorFactory> monitor_factories{};
    return monitor_factories;
}

class MonitorRegistry {
public:
    explicit MonitorRegistry(const std::vector<MonitorFactory>& factories) {
        monitors_.reserve(factories.size());
        std::ranges::transform(factories, std::back_inserter(monitors_), [](const auto& factory) {
            return factory();
        });
    }

    ~MonitorRegistry() = default;

    MonitorRegistry(const MonitorRegistry&) = delete;
    MonitorRegistry(MonitorRegistry&&) = delete;

    MonitorRegistry& operator=(const MonitorRegistry&) = delete;
    MonitorRegistry& operator=(MonitorRegistry&&) = delete;

    const std::vector<std::unique_ptr<Monitor>>& getMonitors() const {
        return monitors_;
    }

private:
    std::vector<std::unique_ptr<Monitor>> monitors_{};
};

#define REGISTER_MONITOR(MonitorClass) \
    namespace { \
    struct Registrar##MonitorClass { \
        Registrar##MonitorClass() { \
            getMonitorFactoryRegistry().push_back([] { return std::make_unique<MonitorClass>(); }); \
        } \
    }; \
    Registrar##MonitorClass registrar##MonitorClass; \
    }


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
REGISTER_MONITOR(CpuMonitor);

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
REGISTER_MONITOR(RamMonitor);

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
REGISTER_MONITOR(CpuTempMonitor);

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
REGISTER_MONITOR(UptimeMonitor);

void clear_screen() { std::cout << "\033[2J\033[1;1H"; }

int main(int, char**) {
    using namespace std::chrono_literals;

    MonitorRegistry monitor_registry(getMonitorFactoryRegistry());

    while (true) {
        clear_screen();

        std::cout << "---- Linux System Monitor ----n\n";
        for (const auto& monitor : monitor_registry.getMonitors()) {
            monitor->print();
        }
        std::cout << "------------------------------------\n";
        std::cout << "Press Ctrl+C to exit." << std::endl;

        std::this_thread::sleep_for(1s);
    }

    return 0;
}
