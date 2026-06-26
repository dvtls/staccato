#pragma once

#include <array>
#include <cstddef>
#include <utility>
#include "key.h"

inline constexpr int PIANO_OCTAVE_KEYS {12};
inline constexpr int PIANO_OCTAVE_COUNT {7};
inline constexpr int CALIBRATION_DURATION_MS {1000};

// Template class for 2D std::array
template <typename T, size_t Row, size_t Col>
class Array2D {
private:
    std::array<std::array<T, Col>, Row> data {};
public:
    // Overloaded operator chains, allowing typical [row][column] access
    std::array<T, Col>& operator[](size_t index) { 
        // Force call of const overload, then remove the const 
        return const_cast<std::array<T, Col>&>(std::as_const(*this)[index]);
    }
    const std::array<T, Col>& operator[](size_t index) const {
        return data[index];
    }
};

class Piano {
private:
    enum class State {
        CALIBRATION,
        OPERATION, 
    };
    Array2D<Key, 7, 12> pianoKeys {}; // without 3 extraneous keys at edges, piano has 7 octaves of 12 keys
    State pianoState { State::CALIBRATION };
    absolute_time_t initTime {};
public:
    void init();
    State getState() const;   
    const char* stateToString(State state);
    const Key& getKey(size_t g, size_t l);
    // Encapsulates piano state machine and conditional data routing to each key
    void route(size_t g, size_t l, int reading, absolute_time_t timestamp);   
};