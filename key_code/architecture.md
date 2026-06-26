## Theory
- There are multiple dimensions to how a note sounds when pressed, notably its dynamics (loudness) and articulation (execution, commonly described on a spectrum from staccato to portato).
- Practically, the dynamics can be inferred based on the instantaneous **velocity** at the point where the hammer hits the string. 
- Likewise, the articulation depends on the **duration** of the key press. The speed of the key release is also important, as it changes how the key decays across different frequencies.

## Architecture

### Objects
- Each piano key is represented by an instance from the `key` class. It encapsulates key data points (recent data values, last key press), a keypress state machine, and interpretation utilities (such as converting from raw data &rarr; distance &rarr; velocity).
    - The 5 most recent data points are tracked for filtering.
- The `piano` class is responsible for "managing" the `key` objects in the piano, formatted as a 7x12 `std::array`. It acts as an intermediary that routes data from core 1 to the correct keys.

## Scanning
- Scanning runs on a constant loop in core 1 because timing is critical for accurate measurements; core 0 handles interpretation, processing, and communication with the Pi 4B.
- The entire keyboard is scanned ~1000x per second - each scan loop must be <1ms. For the sake of simplicity, a generous ~1us of settle time is allowed between channel changes. 

## Interpreting

### State Machine Logic
- A key can have 2 states: ON and OFF. A simple threshold is used to determine whether a key is on or off. 