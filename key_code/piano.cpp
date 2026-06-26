#include "piano.h"

void Piano::init() {
    initTime = get_absolute_time();
}

Piano::State Piano::getState() const { return pianoState; }

const char* Piano::stateToString(Piano::State state) {
    switch (state) {
        case Piano::State::CALIBRATION:  return "CALIBRATION";
        case Piano::State::OPERATION:  return "OPERATION";
        default: return "UNKNOWN";
    }
}

const Key& Piano::getKey(size_t g, size_t l) {
    return pianoKeys[g][l];
}

void Piano::route(size_t g, size_t l, int reading, absolute_time_t timestamp) {
    switch (pianoState) {
        case State::CALIBRATION:
            pianoKeys[g][l].writeBaseline(reading);
            if (absolute_time_diff_us(initTime, get_absolute_time()) / 1000 > CALIBRATION_DURATION_MS) {
                pianoState = State::OPERATION;
            }
            break;
        case State::OPERATION:
            pianoKeys[g][l].update(reading, timestamp);
            break;
    }
}