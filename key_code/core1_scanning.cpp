#include "core1_scanning.h"
#include "piano.h"
#include "mux.h"
#include "constants.h"
#include "pico/multicore.h"

#include "bsp/board_api.h"
#include "tusb.h"

#include <cassert>

queue_t multicoreQueue; // multicore FIFO buffer
queue_t statsMulticoreQueue; // multicore FIFO buffer, exclusively to monitor performance
LocalMux hc4067;
GlobalMux mcp3008;

void core1_entry() {
    // Core initialization check
    multicore_fifo_push_blocking(CORE1_FLAG);
    uint32_t g {multicore_fifo_pop_blocking()};
    assert(g == CORE1_FLAG && "Cores are not synchronized (Core 1 side)");
    
    hc4067.init();
    mcp3008.init();
    queue_init(&multicoreQueue, sizeof(Datapoint), QUEUE_LENGTH);
    queue_init(&statsMulticoreQueue, sizeof(Reportpoint), QUEUE_LENGTH);
    multicore_fifo_push_blocking(CORE1_INIT_OK);

    while (true) {
        sensorReadRoutine();
    }
}

void sensorReadRoutine() {
    int missedCycle {};
    absolute_time_t start = get_absolute_time();
    for (size_t g = 0; g < PIANO_OCTAVE_COUNT; g++) {
        
        size_t corrected_g {};
        if (g == 1) { corrected_g = 2; }
        else if (g == 2) {corrected_g = 3; }
        else if (g == 3) { corrected_g = 1; }
        else { corrected_g = g; }

        for (size_t l = 0; l < PIANO_OCTAVE_KEYS; l++) {
            tud_task();
            hc4067.setAddress(l);
            // busy_wait_us(SETTLE_DELAY_US);  // channel switch settle time
            
            // Fix wrong octave issue at the root by hard rewiring octaves
            Datapoint sensorReading {mcp3008.readChannel(g), get_absolute_time(), corrected_g, l};
            if (!queue_try_add(&multicoreQueue, &sensorReading)) {
                missedCycle++;
                assert(false && "failed to add sensorReading to multicoreQueue");
            }
        }
    }
    #ifdef SCAN_TIME_MONITOR
    int64_t operationTime { absolute_time_diff_us(start, get_absolute_time()) };
    Reportpoint data { operationTime, missedCycle };
    if (!queue_try_add(&statsMulticoreQueue, &data)) {
        assert(false && "failed to add operationTime to statsMulticoreQueue");
    }
    #endif
    
    sleep_until(delayed_by_us(start, READ_DELAY_US));
}