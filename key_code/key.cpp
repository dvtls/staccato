#include "key.h"

#include <numeric>
#include "pico/util/queue.h"

/*
GETTERS
*/
int Key::getLastRaw() const { return lastRaw; }

int Key::getLastProcessed() const {return lastProcessed; }
    
absolute_time_t Key::getLastTime() const { return lastPress; }

int Key::getBaseline() const { return normBaseline; }

/*
WRITING DATA
*/
void Key::writeBaseline(int baseline) { normBaseline = baseline; }

void Key::update(int value, absolute_time_t time) {
    lastPress = time;
    lastRaw = applyBaselineNorm(value);
    lastProcessed = applyBaselineNorm(value);
    // Processing
    applyEMAFilter();
}

/*
PROCESSING UTILITIES
*/
int Key::applyBaselineNorm(int raw) { return raw - normBaseline + NORM_FLOOR; }
int Key::applyRatioNorm(size_t l, int raw) {
    return 0;
}
void Key::applyEMAFilter() {
    lastProcessed = EMA_ALPHA * lastRaw + (1 - EMA_ALPHA) * lastEMA;
    lastEMA = lastProcessed;
}
