#ifdef NDEBUG
    #warning "NDEBUG defined (asserts disabled)"
#else
    #warning "NDEBUG not defined (asserts enabled)"
#endif

#include "constants.h"
#include "utilities.h"
#include "key.h"
#include "mux.h"
#include "core1_scanning.h"
#include "time_monitor.h"
#include "piano.h"

#include <stdio.h>
#include <cassert>
#include <cmath> 

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"

#include "bsp/board_api.h"
#include "tusb.h"

TimeMonitor<READ_FREQUENCY> scanTimeMonitor;
TimeMonitor<10000> processTimeMonitor;
Piano piano;

void midi_task(Key& key) {
    static uint32_t start_ms = 0;
    uint8_t const cable_num = 0;  // MIDI jack associated with USB endpoint
    uint8_t const channel   = 0; // channel 1

    // Continuously drain RX buffer to avoid IO blocking, even though receive is unused
    // (TUSB MIDI always creates input and output port/jack descriptors even if unused)
    while (tud_midi_available()) {
        uint8_t packet[4];
        tud_midi_packet_read(packet);
    }

    Key::pressState event = key.getState();
    uint8_t vel = abs(vel = key.getLastVelocityAsMIDI());
    switch (event) {
        case Key::pressState::PRESSED: {
            uint8_t note_on[3] = {0x90 | channel, key.getAddressAsMIDI(), vel };
            tud_midi_stream_write(cable_num, note_on, 3);
            break;
        }
        case Key::pressState::NOT_PRESSED: {
            // Fluidsynth does not consider release velocity of key
            uint8_t note_off[3] = {0x80 | channel, key.getAddressAsMIDI(), vel };
            tud_midi_stream_write(cable_num, note_off, 3);
            break;
        }
        default:
            break;
    }
}

void serial_monitor_task(const Key& key) {
    #ifdef SERIAL_MONITOR
    static constexpr int serialDebuffCap {5};
    static std::array<int, PIANO_OCTAVE_KEYS> serialDebuffCounter {};
    size_t g = key.getAddress()[0];
    size_t l = key.getAddress()[1];
    if (g == LOCAL_MUX_ADDRESS) { // select specific octave to print
        if (serialDebuffCounter[l] < serialDebuffCap - 1) {
            serialDebuffCounter[l]++;
        }
        else {
            serialDebuffCounter[l] = 0;
            char buf[64] {};
            uint32_t len = snprintf(buf, sizeof(buf), "%" PRIu64 ",%d,%.2f,%.2f,%d\n", (uint64_t)key.getlastRecordTime(), 
                l, key.getLastProcessed(), key.getLastDistance(), key.getLastVelocityAsMIDI());
            tud_cdc_print(buf, len);
        }
    }
    #endif // SERIAL_MONITOR
}

void process_time_monitor_task(absolute_time_t start) {
    #ifdef PROCESS_TIME_MONITOR // measures time to process one key
processTimeMonitor.recordTime(absolute_time_diff_us(start, get_absolute_time()));
    if (processTimeMonitor.isReady()) {
        Stats report = processTimeMonitor.getReport();
        char buf[128];
        uint32_t len = snprintf(buf, sizeof(buf), "Process//min: %lld, max: %lld, avg: %lld\n", 
            report.minTime, report.maxTime, report.avgTime);
        tud_cdc_print(buf, len);
        processTimeMonitor.clear();
    }
    #endif // PROCESS_TIME_MONITOR
}

void scan_time_monitor_task() {
    #ifdef SCAN_TIME_MONITOR // measures time to scan all 88 keys once
    Reportpoint report;
    if (queue_try_remove(&statsMulticoreQueue, &report)) {
        scanTimeMonitor.recordTime(report.operationTime);
        scanTimeMonitor.recordMisses(report.missedCycles);
        if (scanTimeMonitor.isReady()) {
            Stats report = scanTimeMonitor.getReport();
            char buf[128] {};
            uint32_t len = snprintf(buf, sizeof(buf), "Scan//min: %lld, max: %lld, avg: %lld, cycle: %lld\n", 
                report.minTime, report.maxTime, report.avgTime, report.cycleTime);
            tud_cdc_print(buf, len);
            scanTimeMonitor.clear();
        }
    }
    #endif // SCAN_TIME_MONITOR
}

void midi_monitor_task(const Key& Key) {
    #ifdef MIDI_MONITOR // prints serial output when key is pressed
    char buf[128] {};
    uint32_t len = snprintf(buf, sizeof(buf), "MIDI: %.*s,%" PRIu8 ",%" PRIu64 "\n", Key.getStateAsString(), Key.getLastVelocityAsMIDI(), Key.getlastRecordTime() / 1000);
    tud_cdc_print(buf, len);
    #endif // MIDI_MONITOR
}

int main() {
    board_init();
    tusb_rhport_init_t dev_init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_AUTO
    };
    tusb_init(BOARD_TUD_RHPORT, &dev_init);
    board_init_after_tusb();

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
    
    // AMBIENT_CALIBRATION cycle begins
    piano.init();

    // Pulling values from queue
    while (true) {
        Datapoint point;
        while (queue_try_remove(&multicoreQueue, &point)) {
            absolute_time_t start = get_absolute_time();
            piano.route(point.globalAdrs, point.localAdrs, point.reading, point.timestamp);
            Key& key = piano.getKey(point.globalAdrs, point.localAdrs);
            if (key.processState()) { 
                midi_task(key); 
                midi_monitor_task(key);
            }
            
            process_time_monitor_task(start);
            serial_monitor_task(key);
        }

        scan_time_monitor_task();
    }

    return 0;
}