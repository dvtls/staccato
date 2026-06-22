#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <string>
#include <string_view>

#include "pico/time.h"
#include "utilities.h"

// EMA filter constant
constexpr float EMA_ALPHA {0.08};
// Normalized key values are shifted to this floor
constexpr int NORM_FLOOR {20};     
// Maximum possible sensor signal value
constexpr int NORM_CEILING {1024};             
// In local-mux array, indexes of black keys
constexpr std::array<size_t, 5> BLACK_KEY_INDEXES {1, 3, 6, 8, 10};
// Ratio that black keys are scaled by to account for physical hammer distance
constexpr float BLACK_KEY_SCALE {2.17647};
// Name of enums, related to their int
constexpr std::array<std::string_view, 2> KEYSTATE_ENUM_NAMES {"NOT_PRESSED", "PRESSED"};

constexpr float KEYPRESS_THRESHOLD {7.5};
constexpr uint64_t KEYPRESS_DEBOUNCE_US {100 * 1000}; // 30ms is safely below fast speed piano can physically be played
/*
KEY CLASS DECLARATION
*/
class Key {
public: // state enumeration
    enum class pressState {
        NOT_PRESSED,
        PRESSED,
    };

private: 
    int lastRaw {};
    float lastProcessed {};
    float lastProcessedEMA {};
    float lastDistance {};
    float lastVelocity {};
    float lastVelocityEMA {};

    absolute_time_t lastRecordTime {}; // the last time data was recorded
    absolute_time_t lastStateTime {}; // the last time the keystate changed
    
    int normBaseline {}; // normalization baseline (subtracting constant)

    bool initialized_ {false}; // prevent usage of Key object with wrong (default) addresses

    pressState keyState {pressState::NOT_PRESSED}; // state machine

    std::array<size_t, 2> address {};
    
public:
    /*
    CONSTRUCTORS
    */
    Key();
    Key(size_t g, size_t l);
    /*
    GETTERS
    */
    int getLastRaw() const;
    int getLastProcessed() const;
    float getLastDistance() const;
    float getLastVelocity() const;

    absolute_time_t getlastRecordTime() const;   

    int getBaseline() const;

    pressState getState() const;
    std::string_view getStateAsString() const;

    const std::array<size_t, 2>& getAddress() const;
    uint8_t getAddressAsMIDI() const;

    /*
    WRITING DATA
    */
    void writeBaseline(int baseline);
    void update(int value, absolute_time_t time);

    /* 
    PROCESSING UTILITIES
    */
    float applyBaselineNorm(float raw) const;
    // Must truncate to int in input parameter because raw is used as index in LUT array
    float toDistance(int raw) const;
    float applyRatioNorm(float raw) const;
    float applyEMAFilter(float raw, float& lastEMA, float lowerClamp, float upperClamp);
    float toVelocity(float newDistance, absolute_time_t newTime);
    
    /*
    STATE MACHINE
    */
    bool processState();
};
