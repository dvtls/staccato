#include "constants.h"
#include "key.h"
#include "mux.h"
#include "core1_scanning.h"
#include "time_monitor.h"
#include "piano.h"

#include <stdio.h>
#include <array>
#include <cassert>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"

TimeMonitor<READ_FREQUENCY> scanTimeMonitor;
Piano piano;

int main() {
    stdio_init_all();
    sleep_ms(2000);
    
    // Launch core 1 and check for initialization
    multicore_launch_core1(core1_entry);
    uint32_t g {multicore_fifo_pop_blocking()};
    assert(g == CORE1_FLAG && "Cores are not synchronized (Core 0 side)");
    multicore_fifo_push_blocking(CORE1_FLAG);

    // Make sure multicoreQueue is initialized on core 1 first
    g = multicore_fifo_pop_blocking();
    assert(g == CORE1_INIT_OK && "Core 1 did not return valid initialization flag");
    
    // Calibration cycle begins
    piano.init();

    // Pulling values from queue
    while (true) {
        Datapoint point;
        if (queue_try_remove(&multicoreQueue, &point)) {
            piano.route(point.global_adrs, point.local_adrs, point.reading, point.timestamp);
            // printf(piano.stateToString(piano.getState()));
            const Key& key = piano.getKey(point.global_adrs, point.local_adrs);
            printf("%d,%d,%d\n", point.local_adrs, point.reading, key.getLastProcessed());
        }
        
        // Cycle time monitoring code
        #ifdef ENABLE_TIME_MONITOR
        int64_t operationTime {};
        if (queue_try_remove(&statsMulticoreQueue, &operationTime)) {
            scanTimeMonitor.recordTime(operationTime);
            if (scanTimeMonitor.isReady()) {
                Stats report = scanTimeMonitor.getReport();
                printf("Min: %lld, max: %lld, avg: %lld, cycle: %lld\n", report.minTime, report.maxTime, report.avgTime, report.cycleTime);
                scanTimeMonitor.clear();
            }
        }
        #endif // ENABLE_TIME_MONITOR
    }

    return 0;
}