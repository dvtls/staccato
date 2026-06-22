# Theory
- There are multiple dimensions to how a note sounds when pressed, notably its dynamics (loudness) and articulation (execution, commonly described on a spectrum from staccato to portato).
- Practically, the dynamics can be inferred based on the instantaneous **velocity** at the point where the hammer hits the string. 
- Likewise, the articulation depends on the **duration** of the key press. The speed of the key release is also important, as it changes how the key decays across different frequencies.

# Architecture

- The flow of data in the Pi Pico 2W is roughly as follows: raw sensor readings &rarr; processed raw data (baseline normalization, EMA) &rarr; rough distance (LUT) &rarr; processed velocity (derivative, EMA)
    - When the piano starts up, it spends a short amount of time recording the passive sensor reading when keys aren't pressed, records it, then subtracts it. This attempts to normalize by removing ambient IR.
    - Distance and velocity are only approximate. Exact measurements are irrelevant - rather, the correct relative behavior (e.g., distinguishing between a fast and slow press) is more important. 
    - The distance LUT is implemented with a compile-time array; see `lut_calculator.py`.
    - The first EMA removes the physical oscillation of the hammer, while the second EMA (velocity) removes reading jitter associated with the fast sampling time.

## Objects
- Each key is represented by an instance from the `key` class, containing key data points, data processing utilities, and state machine logic.
- The `piano` class is responsible for "managing" the `key` objects in the piano, formatted as a 7x12 `std::array` (packaged as `Array2D`). It can be thought of as an intermediary that "routes" data from core 1 to each key.

## Scanning
- One scanning loop checks all 84 sensors once in sequence, ideally taking <1ms execution time. It runs exclusively on core 0 at 1khz while core 0 handles processing and communication with the pi 4B.
    - Cycle execution time and missed reads (due to overflowing queue) can be checked via the `timeMonitor` class, implemented in `time_monitor.h`.

## Calibration

- To make key presses feel consistent (accounting for hardware/sensor differences), a few different types of calibration have been implemented.
    - A basic calibration sequence runs during the first few seconds of every startup. The ambient IR signal is recorded and subtracted from each key ("baseline normalization"). This differs with every startup (depending on the environment) and the baseline is stored in `Key::normBaseline`.


## Interpreting

### State Machine Logic
- A key can have 2 states: ON and OFF. A simple threshold is used to determine whether a key is on or off. 