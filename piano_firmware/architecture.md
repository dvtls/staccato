# Piano Firmware Architecture

## Theory

- There are multiple dimensions to how a note sounds when pressed, notably its dynamics (loudness) and articulation (execution, commonly described on a spectrum from staccato to portato).
- Practically, the dynamics can be inferred based on the instantaneous **velocity** at the point where the hammer hits the string. Likewise, the articulation depends on the **duration** of the key press. The speed of the key release is also important, as it changes how the key decays across different frequencies.
- These properties are communicated easily to FluidSynth via the MIDI protocol.

## Overview

- The flow of data on the Pico side is as follows: raw sensor readings &rarr; processed raw data (baseline normalization, EMA) &rarr; rough distance (LUT) &rarr; processed velocity (derivative, EMA)
  - When the piano starts up, it spends a short amount of time recording the passive sensor reading when keys aren't pressed, records it, then subtracts it. This attempts to normalize by removing ambient IR.
  - Distance and velocity are only approximate. Exact measurements are irrelevant - rather, the correct relative behavior (e.g., distinguishing between a fast and slow press) is more important.
  - The distance LUT is implemented with a compile-time array; see `lut_calculator.py`.
  - The first EMA removes the physical oscillation of the hammer, while the second EMA (velocity) removes reading jitter associated with the fast sampling time.

## Objects

- Each key is represented by an instance from the `key` class, containing key data points, data processing utilities, and state machine logic.
- The `piano` class is responsible for "managing" the `key` objects in the piano, formatted as a 7x12 `std::array` (packaged as `Array2D`). It can be thought of as an intermediary that "routes" data from core 1 to each key.

## Scanning

- One scanning loop checks all 84 sensors once in sequence, ideally taking <1ms execution time. It runs exclusively on core 1 at 1khz while core 0 handles processing and communication with the 4B.
  - Cycle execution time and missed reads (typically from overflowing queue) can be checked in Serial after enabling the `SCAN_TIME_MONITOR` in `CMakeLists.txt`.
  - A utility for measuring the amount of time a scan takes is implemented via the `timeMonitor` class in `time_monitor.h`.

## Calibration

- To make key presses feel consistent (accounting for hardware/sensor differences), a few different types of calibration have been implemented.
  - A basic calibration sequence runs during the first few seconds of every startup. The ambient IR signal is recorded and subtracted from each key ("baseline normalization"). This differs with every startup (depending on the environment) and the baseline is stored in `Key::normBaseline`.
  - A hardware calibration sequence, which scales the readings from each sensor, can be activated by defining the `HARDWARE_CALIBRATION_MODE` macro. This sequence records the max (normalized) values from each sensor for a predefined amount of time before printing a 7x12 C-style array of scaling constants that adjust all readings to `NORMALIZE_TO_WHITE` or `NORMALIZE_TO_BLACK`.
    - Due to the physical design, black keys travel a max distance roughly `BLACK_KEY_SCALE` or ~2.17647 times greater. Based on the parameters of the LUT (reading 610 for 16mm), a black reading of 16 * 2.17647 = 34.82352mm gives a reading of approximately 870, or roughly 870/610 = 1.426 times greater at this point on the curve.
    - To account for this, there are two separate "normalize_to" constants: one for white, and one for black. Note that `NORMALIZE_TO_BLACK` must remain below 1024 even with the 1.426x multiplier.

## Filtering

- On top of calibration, the output signal relies on 2 layers of EMA (exponential moving average) filtering: once at the distance level (to smooth out physical hammer oscillation) and once at the velocity level (to smooth out calculation-related jitter from instantaneous velocity).
- The system experiences 2 types of noise from physical hammer oscillation: a release-tied oscillation (often seen on black keys, oscillating near the bottom of signal range on release) and a stable-state-tied oscillation (seen on some white keys, oscillating around stable keypress on). The former can be fixed with a sufficiently high ON threshold, and the latter can be fixed using hysteresis (real keypresses almost always return to base distance before rising again no matter how fast, while oscillations remain near stable state).
