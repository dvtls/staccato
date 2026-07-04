#include "key.h"
#include "constants.h"

#include <algorithm>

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
float Key::getLastRaw() const { return lastRaw; }

float Key::getLastProcessed() const {return lastProcessed; }

float Key::getLastDistance() const { return lastDistance; }

float Key::getLastVelocity() const { return lastVelocity; }

uint8_t Key::getLastVelocityAsMIDI() const {
    int result = getLastVelocity() * VEL_NORM_CONST;
    assert(result >= 0 && result <= 127 && "Velocity in getVelocityAsMidi() is out of bounds");
    return static_cast<uint8_t>(clamp(result, 0.0, 127.0));
}
    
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
    float normalized = applyHardwareNorm(applyBaselineNorm(value));
    lastRaw = normalized;
    lastProcessed = std::clamp(applyEMAFilter(normalized, lastProcessedEMA, EMA_ALPHA_RAW), 
        NORM_FLOOR, NORM_CEILING);
    float distance = applyDistanceRatio(toDistance((lastProcessed)));
    lastVelocity = toVelocity(distance, time);
    lastVelocity = applyEMAFilter(lastVelocity, lastVelocityEMA, EMA_ALPHA_VEL);
    
    // Should be updated after velocity calculated since last values needed
    lastDistance = distance;
    lastRecordTime = time;
}

/*
PROCESSING UTILITIES
*/
float Key::applyBaselineNorm(float raw) const { return std::clamp(raw - normBaseline + NORM_FLOOR, NORM_FLOOR, NORM_CEILING); }

float Key::applyHardwareNorm(float raw) const {
    assert(initialized_); // prevent usage of wrong local address
    float diff = raw - NORM_FLOOR;
    return std::clamp(NORM_FLOOR + diff * TUNING_CONSTANTS[address[0]][address[1]], NORM_FLOOR, NORM_CEILING);
}

float Key::applyDistanceRatio(float raw) const {
    assert(initialized_); // prevent usage of wrong local address
    bool isNotBlackKey = std::find(BLACK_KEY_INDEXES.begin(), BLACK_KEY_INDEXES.end(), address[1]) == BLACK_KEY_INDEXES.end();
    // Black key hammers have the same default position but actually change distance ~twice as fast due to positioning
    float result = isNotBlackKey ? raw : BASE_DISTANCE + (raw - BASE_DISTANCE) / BLACK_KEY_SCALE; 
    return result;
}

float Key::applyEMAFilter(float raw, float& lastEMA, float alpha) {
    float result = alpha * raw + (1 - alpha) * lastEMA;
    lastEMA = result; // update the appropriate global variable for tracking between function calls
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
            if (lastDistance > KEYPRESS_ON_THRESHOLD) {
                keyState = pressState::PRESSED;
                lastStateTime = get_absolute_time();
                return true;
            }
            return false;
        case pressState::PRESSED:
            if (lastDistance < KEYPRESS_OFF_THRESHOLD) {
                keyState = pressState::NOT_PRESSED;
                lastStateTime = get_absolute_time();
                return true;
            }
            return false;
        default:
            return false; // assume no change
    }
}