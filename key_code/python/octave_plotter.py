# PRINT STATEMENT:
# printf("%d,%d,%d\n", point.localAdrs, point.reading, key.getLastProcessed());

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
            parts = line.split(',')
            ch   = int(parts[0])
            raw = int(parts[1])
            norm = float(parts[2])
            dist = float(parts[3])
            vel  = float(parts[4])
            data[ch].append(raw)
            lines[ch].set_data(range(len(data[ch])), data[ch])
        except (ValueError, IndexError):
            print(f'[MALFORMED] {line}')

ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()