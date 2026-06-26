#pragma once

#include <cstdint>
#include <cstddef>
#include <pico/util/queue.h>

inline constexpr std::uint32_t CORE1_FLAG {0xDEAD};
inline constexpr std::uint32_t CORE1_INIT_OK {0xBEEF};
extern queue_t multicoreQueue;
extern queue_t statsMulticoreQueue;
constexpr int QUEUE_LENGTH {32};    // number of spaces in multicore FIFO buffer for scanning data
constexpr int READ_FREQUENCY {1000};
constexpr double READ_DELAY_US {1000 * 1000 / READ_FREQUENCY};
constexpr double SETTLE_DELAY_US {1};

// Each sensor reading is grouped with its read time
struct Datapoint {
    int reading;
    uint64_t timestamp;
    size_t global_adrs;
    size_t local_adrs;
};

void core1_entry();

void sensorReadRoutine();