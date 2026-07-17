#include "piano.h"
#include "utilities.h"
#include "constants.h"

#include <cmath>

void Piano::init() { 
    initTime = get_absolute_time(); 
}

Piano::State Piano::getState() const { return pianoState; }

const char* Piano::stateToString(Piano::State state) {
    switch (state) {
        case Piano::State::HARDWARE_CALIBRATION:    return "HARDWARE_CALIBRATION";
        case Piano::State::AMBIENT_CALIBRATION:     return "AMBIENT_CALIBRATION";
        case Piano::State::OPERATION:               return "OPERATION";
        case Piano::State::OFF:                     return "OFF";
        default:                                    return "UNKNOWN";
    }
}

Key& Piano::getKey(size_t g, size_t l) {
    return pianoKeys[g][l];
}

void Piano::route(size_t g, size_t l, int reading, absolute_time_t timestamp) {
    switch (pianoState) {
        case State::AMBIENT_CALIBRATION: {
            pianoKeys[g][l].writeBaseline(reading);
            if (absolute_time_diff_us(initTime, get_absolute_time()) / 1000 > AMBIENT_CALIBRATION_DURATION_MS) {
                #ifdef HARDWARE_CALIBRATION_MODE
                char buf[64] {};
                uint32_t len = snprintf(buf, sizeof(buf), "Ambient done\n");
                tud_cdc_print(buf, len);
                pianoState = State::HARDWARE_CALIBRATION;
                #else
                pianoState = State::OPERATION;
                #endif // HARDWARE_CALIBRATION_MODE
            }
            break;
        }

        case State::OPERATION: {
            pianoKeys[g][l].update(reading, timestamp);
            break;
        }

        case State::HARDWARE_CALIBRATION: {
            static absolute_time_t start = get_absolute_time();
            static Array2D<float, 7, 12> maxValues {};
            static Array2D<float, 7, 12> lastEMAValues { NORM_FLOOR };

            float filteredReading = pianoKeys[g][l].applyEMAFilter(reading, lastEMAValues[g][l], 0.05);
            if (filteredReading > maxValues[g][l]) { 
                maxValues[g][l] = filteredReading;
            }
            if (absolute_time_diff_us(start, get_absolute_time()) / 1000 > HARDWARE_CALIBRATION_DURATION_MS) { 
                pianoState = State::OFF;
                Array2D<float, 7, 12> tuningConsts { 1.0 };
                char buf[128] {};

                for (size_t r = 0; r < tuningConsts.rows(); r++) {
                    size_t pos = 0;
                    pos += snprintf(buf + pos, sizeof(buf) - pos, "{");
                    for (size_t c = 0; c < tuningConsts.cols(); c++) {
                        maxValues[r][c] = pianoKeys[r][c].applyBaselineNorm(maxValues[r][c]); // apply baseline norm. first
                        if (abs(maxValues[r][c] - NORM_FLOOR) > 20) { // filtering out random noise for unpressed keys; 20-step threshold
                            int diff = maxValues[r][c] - NORM_FLOOR; // scale the difference from the floor, not the value itself
                            if (std::find(BLACK_KEY_INDEXES.begin(), BLACK_KEY_INDEXES.end(), c) != BLACK_KEY_INDEXES.end()) {
                                tuningConsts[r][c] = (NORMALIZE_TO_BLACK - NORM_FLOOR) / diff; // black key
                            }
                            else {
                                tuningConsts[r][c] = (NORMALIZE_TO_WHITE - NORM_FLOOR) / diff; // white key
                            }
                        }
                        pos += snprintf(buf + pos, sizeof(buf) - pos, "%.2f", tuningConsts[r][c]);
                        if (c != tuningConsts.cols() - 1) { pos += snprintf(buf + pos, sizeof(buf) - pos, ","); }
                    }
                    pos += snprintf(buf + pos, sizeof(buf) - pos, "}");
                    if (r != tuningConsts.rows() - 1) { pos += snprintf(buf + pos, sizeof(buf) - pos, ","); }
                    pos += snprintf(buf + pos, sizeof(buf) - pos, "\n");
                    tud_cdc_print(buf, pos);
                }
            }
            break;
        }

        case State::OFF: { break; } // do nothing 

        default: { break; } // do nothing 
    }
}