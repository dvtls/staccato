#pragma once

#include <array>
#include <numeric>
#include <cstdint>

struct Stats {
    int64_t minTime {};
    int64_t maxTime {};
    int64_t avgTime {};
    int64_t cycleTime {}; // number of time to cycle through all read cycles as stored in N during initialization
    int missedCycles {};
};

#ifdef SCAN_TIME_MONITOR
template <size_t N>
class TimeMonitor {
private:
    std::array<int64_t, N> data {};
    size_t count {0};
    int64_t minTime {};
    int64_t maxTime {};
    absolute_time_t startTime {};
    int misses {};
public:
    bool recordTime(int64_t value) {
        // Tracking max/min
        if (count == 0) {
            minTime = value;
            maxTime = value;
            startTime = get_absolute_time();
        }
        else {
            minTime = value < minTime ? value : minTime;
            maxTime = value > maxTime ? value : maxTime;
        }
        // Recording value
        if (count < N) {
            data[count] = value;
            count++;
            return true;
        }
        // Monitor is already full (after-the-fact; there exists a value that can't be accomodated)
        else {
            return false;
        }
    }
    
    // Record the number of missed cycles in the scanning loop
    void recordMisses(int newMisses) {
        misses += newMisses;
    }

    // Monitor is full (can be used before-the-fact)
    bool isReady() const { return count >= N; }

    bool isEmpty() const { return count == 0; }

    Stats getReport() const {
        // Narrowing conversion
        return {
            minTime,
            maxTime,
            std::accumulate(data.begin(), data.begin() + count, int64_t{0}) / count,
            absolute_time_diff_us(startTime, get_absolute_time()),
            misses,
        };
    }

    void clear() {
        count = 0;
        data = {};
        minTime = 0;
        maxTime = 0;
        misses = 0;
    }
};

#else // SCAN_TIME_MONITOR not defined

// Blank declaration so that #ifdef guards aren't needed throughout code
template <size_t N>
class TimeMonitor {
public:
    bool recordTime(int64_t value) { return true; }
    bool isReady() const { return false; }
    bool isEmpty() const { return false; }

    Stats getReport() const { return { }; }
    void clear() { }
};

#endif // SCAN_TIME_MONITOR