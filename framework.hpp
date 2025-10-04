#pragma once

class Monitor {
public:
    virtual ~Monitor() = default;
    virtual void print() = 0;
};

#define EXPORT_MONITOR(MonitorClass) \
    extern "C" Monitor* createMonitor() { return new MonitorClass{}; }
