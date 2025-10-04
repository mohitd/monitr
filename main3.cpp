#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <csignal>

#include <dlfcn.h>

#include "framework.hpp"

struct DlCloser {
    void operator()(void* handle) const {
        if (handle) {
            ::dlclose(handle);
        }
    }
};

// Define a type alias for the unique_ptr with the custom deleter
using DlHandlePtr = std::unique_ptr<void, DlCloser>;

void clear_screen() { std::cout << "\033[2J\033[1;1H"; }

static std::atomic_bool stop_loop = false;

static void signal_handler(int signum) {
    if (signum == SIGINT) {
        stop_loop = 1;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: ./monitr <path-to-monitors-txt>\n";
        return -1;
    }
    std::signal(SIGINT, signal_handler);
    using namespace std::chrono_literals;

    std::vector<DlHandlePtr> handles{};
    std::vector<std::unique_ptr<Monitor>> monitors{};

    std::ifstream monitors_file{argv[1]};
    std::string line;
    while (std::getline(monitors_file, line)) {
        DlHandlePtr handle{::dlopen(line.c_str(), RTLD_NOW), DlCloser{}};
        using MonitorCreateFn = Monitor*(*)();
        MonitorCreateFn monitor_create_fn = (MonitorCreateFn)::dlsym(handle.get(), "createMonitor");
        std::unique_ptr<Monitor> monitor{monitor_create_fn()};

        monitors.emplace_back(std::move(monitor));
        handles.emplace_back(std::move(handle));
    }

    while (!stop_loop) {
        clear_screen();

        std::cout << "---- Linux System Monitor ----n\n";
        for (const auto& monitor : monitors) {
            monitor->print();
        }
        std::cout << "------------------------------------\n";
        std::cout << "Press Ctrl+C to exit." << std::endl;

        std::this_thread::sleep_for(1s);
    }

    return 0;
}
