#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <string_view>

#include "pico/time.h"
#include "constants.h"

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
    float lastRaw {};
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
    float getLastRaw() const;
    float getLastProcessed() const;
    float getLastDistance() const;
    float getLastVelocity() const;
    uint8_t getLastVelocityAsMIDI() const;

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
    float applyHardwareNorm(float raw) const;
    // Must truncate to int in input parameter because raw is used as index in LUT array
    float toDistance(int raw) const;
    float applyDistanceRatio(float raw) const;
    float applyEMAFilter(float raw, float& lastEMA, float alpha);
    float toVelocity(float newDistance, absolute_time_t newTime);
    
    /*
    STATE MACHINE
    */
    bool processState();
};
