# plots readings from multiple keys in the same octave (for comparison/calibration)
# NOTE: this was an early test script that relied on editing the SERIAL_MONITOR output 
# format in main.cpp to function properly; it may not work correctly now

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import numpy as np
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
MAX_POINTS = 5000
NUM_SENSORS = 12

data = [deque(maxlen=MAX_POINTS) for _ in range(NUM_SENSORS)]
ser = serial.Serial(PORT, BAUD)

fig, ax = plt.subplots()
lines = [ax.plot([], [], label=f'key {i}')[0] for i in range(NUM_SENSORS)]

mask = [2, 3, 4]
for i in range(NUM_SENSORS):
    if i not in mask:
        lines[i].set_visible(False)

ax.legend()
ax.set_ylabel('raw reading')
ax.set_xlabel('points')
ax.set_xlim(0, MAX_POINTS)
ax.set_ylim(0, 1024)

def update(frame):
    while ser.in_waiting:
        line = ser.readline().decode('utf-8').strip()
        try:
            label, value, filter = line.split(',')
            label = int(label)
            value = int(value)
            data[label].append(value)
            lines[label].set_data(range(len(data[label])), data[label])
        except ValueError:
            pass # skip malformed lines

ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()