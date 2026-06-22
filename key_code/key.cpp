#include "key.h"
#include "constants.h"

#include <numeric>
#include <algorithm>
#include <cmath>
#include "pico/util/queue.h"

/*
CONSTRUCTORS
*/
Key::Key() = default;

Key::Key(size_t g, size_t l) : address{g, l} {
    initialized_ = true;
};

/*
GETTERS
*/
int Key::getLastRaw() const { return lastRaw; }

int Key::getLastProcessed() const {return lastProcessed; }

float Key::getLastDistance() const { return lastDistance; }

float Key::getLastVelocity() const { return lastVelocity; }
    
absolute_time_t Key::getlastRecordTime() const { return lastRecordTime; }

int Key::getBaseline() const { return normBaseline; }

Key::pressState Key::getState() const { return keyState; }

std::string_view Key::getStateAsString() const { 
    auto index = static_cast<size_t>(keyState);
    return index >= 0 && index < KEYSTATE_ENUM_NAMES.size() ? KEYSTATE_ENUM_NAMES[index] : "UNKNOWN";
}

const std::array<size_t, 2>& Key::getAddress() const {
    return address;
}
uint8_t Key::getAddressAsMIDI() const {
    return (uint8_t)(24 + address[0] * 12 + address[1]); // narrowing from int to uint8_t
}


/*
WRITING DATA
*/
void Key::writeBaseline(int baseline) { normBaseline = baseline; }

void Key::update(int value, absolute_time_t time) {
    int normalized = applyBaselineNorm(value);
    lastRaw = normalized;
    lastProcessed = applyEMAFilter(normalized, lastProcessedEMA, NORM_FLOOR, NORM_CEILING);
    float distance = applyRatioNorm(toDistance((lastProcessed)));
    lastVelocity = toVelocity(distance, time);
    lastVelocity = applyEMAFilter(lastVelocity, lastVelocityEMA, -500, 500);
    
    // Should be updated after velocity calculated since last values needed
    lastDistance = distance;
    lastRecordTime = time;
}

/*
PROCESSING UTILITIES
*/
float Key::applyBaselineNorm(float raw) const { return std::clamp(raw - normBaseline + NORM_FLOOR, 
    static_cast<float>(NORM_FLOOR), 
    static_cast<float>(NORM_CEILING)); }

float Key::applyRatioNorm(float raw) const {
    assert(initialized_); // prevent usage of wrong local address
    bool isNotBlackKey = std::find(BLACK_KEY_INDEXES.begin(), BLACK_KEY_INDEXES.end(), address[1]) == BLACK_KEY_INDEXES.end();
    // For black key hammers have the same default position but actually change distance ~twice as fast due to positioning
    float result = isNotBlackKey ? raw : BASE_DISTANCE + (raw - BASE_DISTANCE) / BLACK_KEY_SCALE; 
    return result;
}

float Key::applyEMAFilter(float raw, float& lastEMA, float lowerClamp, float upperClamp) {
    float result = std::clamp(EMA_ALPHA * raw + (1 - EMA_ALPHA) * lastEMA, lowerClamp, upperClamp);
    lastEMA = result;
    return result;
}

float Key::toDistance(int raw) const {
    assert(raw >= 0 && raw < DISTANCE_LUT.size() && "Input to toDistance() is out of bounds");
    return DISTANCE_LUT[raw];
}

float Key::toVelocity(float newDistance, absolute_time_t newTime) {
    return (newDistance - lastDistance) / (absolute_time_diff_us(lastRecordTime, newTime) / 1000000.0f);
}

bool Key::processState() {
    switch (keyState) {
        case pressState::NOT_PRESSED:
            if (lastDistance > KEYPRESS_THRESHOLD 
            && absolute_time_diff_us(lastStateTime, get_absolute_time()) > KEYPRESS_DEBOUNCE_US) {
                keyState = pressState::PRESSED;
                lastStateTime = get_absolute_time();
                return true;
            }
            return false;
        case pressState::PRESSED:
            if (lastDistance < KEYPRESS_THRESHOLD
            && absolute_time_diff_us(lastStateTime, get_absolute_time()) > KEYPRESS_DEBOUNCE_US) {
                keyState = pressState::NOT_PRESSED;
                lastStateTime = get_absolute_time();
                return true;
            }
            return false;
        default:
            return false; // assume no change
    }
}