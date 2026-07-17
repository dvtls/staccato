#pragma once

#include <array>
#include <cstddef>
#include "key.h"
#include "utilities.h"
#include "constants.h"

class Piano {
private:
    enum class State {
        AMBIENT_CALIBRATION,
        HARDWARE_CALIBRATION,
        OPERATION, 
        OFF,
    };
    Array2D<Key, 7, 12> pianoKeys; // without 3 extraneous keys at edges, piano has 7 octaves of 12 keys
    State pianoState {State::AMBIENT_CALIBRATION};
    absolute_time_t initTime {};
public:
    Piano() {
        for (size_t g = 0; g < 7; g++) {
            for (size_t l = 0; l < 12; l++) {
                pianoKeys[g][l] = Key(g, l);
            }
        }
    }
    // Set up initial timer, assign locations to each key
    void init();
    State getState() const;   
    const char* stateToString(State state);
    Key& getKey(size_t g, size_t l);
    // Encapsulates piano state machine and conditional data routing to each key
    void route(size_t g, size_t l, int reading, absolute_time_t timestamp);   
};