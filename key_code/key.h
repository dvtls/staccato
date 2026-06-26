#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <cassert>

#include "pico/time.h"

constexpr double EMA_ALPHA = 0.03;
inline constexpr int NORM_FLOOR {20};                   // normalized key values are shifted to this floor
constexpr std::array<size_t, 5> BLACK_KEY_INDEXES {1, 3, 6, 8, 10};
constexpr double BLACK_KEY_SCALE {0.5};

/*
CIRCULAR BUFFER TEMPLATE CLASS
*/
template <typename T, size_t N>
class CircularBuffer {
private:
    std::array<T, N> buffer {};
    size_t index {0};
    bool full {false};
public:
    // Add value and increment index to next valid
    void push(T value) {
        buffer[index] = value;
        // Buffer cannot be "uncleared" after it is full anyway
        if ((index + 1) >= N) { full = true; }
        index = (index + 1) % N; 
        // Value shouldn't be out of bounds
        assert(index < N);
    }
    // Get the value that was pushed n values in advance
    T getNStepsBack(size_t n) const {
        assert(n >= 1 && n <= N && "getPreviousN() call was out of bounds");
        return buffer[(index - n + N) % N];
    }
    
    // Get last value (n=1 means last value)
    T getLast() const { return getNStepsBack(1); }

    const std::array<T, N>& getArray() const { return buffer; }

    // Maximum number of values that can be held
    size_t capacity() const { return buffer.size(); }

    // Current number of values in buffer (can be <N if 5 values weren't pushed)
    size_t size() const { return full ? buffer.size() : index; }

    bool isFull() const { return full; };
};

/*
KEY CLASS DECLARATION
*/
class Key {
private: 
    int lastRaw {}; // -1 means not initialized
    absolute_time_t lastPress {};
    float lastProcessed {};
    float lastEMA {};
    int normBaseline {}; // normalization baseline (subtracting constant)
    enum pressState {
        NOT_PRESSED,
        PRESSED,
    };
    
public:
    /*
    GETTERS
    */
    int getLastRaw() const;
    int getLastProcessed() const;
    absolute_time_t getLastTime() const;   
    int getBaseline() const;
    /*
    WRITING DATA
    */
    void writeBaseline(int baseline);
    void update(int value, absolute_time_t time);
    /* 
    PROCESSING UTILITIES
    */
    int applyBaselineNorm(int raw);
    int applyRatioNorm(size_t l, int raw);
    void applyEMAFilter();
};

