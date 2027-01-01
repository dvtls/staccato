# plots comparison of sensor output signals before and after EMA filtering
# NOTE: this was an early test script that relied on editing the SERIAL_MONITOR output 
# format in main.cpp to function properly; it may not work correctly now

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
MAX_POINTS = 5000

ACTIVE_CHANNELS = [2, 3, 4]

ser = serial.Serial(PORT, BAUD)

fig, (ax_raw, ax_filtered) = plt.subplots(2, 1, figsize=(10, 8))

raw_data    = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
filter_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
raw_lines    = { ch: ax_raw.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
filter_lines = { ch: ax_filtered.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }

for ax, title in zip([ax_raw, ax_filtered], ['Raw', 'Filtered']):
    ax.legend()
    ax.set_ylabel('reading')
    ax.set_xlabel('points')
    ax.set_xlim(0, MAX_POINTS)
    ax.set_ylim(0, 1024)
    ax.set_title(title)

def update(frame):
    while ser.in_waiting:
        line = ser.readline().decode('utf-8').strip()
        try:
            label, value, filter_value = line.split(',')
            label        = int(label)
            value        = int(value)
            filter_value = int(filter_value)
            if label in ACTIVE_CHANNELS:
                raw_data[label].append(value)
                filter_data[label].append(filter_value)
                raw_lines[label].set_data(range(len(raw_data[label])), raw_data[label])
                filter_lines[label].set_data(range(len(filter_data[label])), filter_data[label])
        except ValueError:
            pass

plt.tight_layout()
ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()