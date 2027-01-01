# plots the pseudo-distances and pseudo-velocities calculated by the firmware from sensor data 
# NOTE: to use, you have to enable SERIAL_MONITOR in CMakeLists.txt and ensure the PORT on line 9 matches

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
WINDOW_SIZE_US = 5 * 1000 * 1000 # 5 sec
SAMPLE_HZ = 1000
MAX_POINTS = int(WINDOW_SIZE_US / (1000 * 1000) * SAMPLE_HZ)

ACTIVE_CHANNELS = [5, 6, 7, 8, 9, 10, 11]

ser = serial.Serial(PORT, BAUD)

# creating and assigning variable names to plots
fig, axes = plt.subplots(3, 2, figsize=(14, 12), width_ratios=[3, 1])
(ax_norm, ax_norm_text), (ax_dist, ax_dist_text), (ax_vel, ax_vel_text) = axes

# configuring plot y axis
plot_config = [
    (ax_norm, 'Processed', 0,   1024  ),
    (ax_dist, 'Distance',  0,   30    ),
    (ax_vel,  'Velocity',  -128,  128 ),
]

# setting up data buffers for each type of data
ts_data   = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
norm_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
dist_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
vel_data  = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }

# plotting empty data lines to be filled later
norm_lines = { ch: ax_norm.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
dist_lines = { ch: ax_dist.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
vel_lines  = { ch: ax_vel.plot ([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }

# threshold
ax_dist.axhline(12, color='gray', linestyle='--', label='up_ths')
ax_dist.axhline(8, color='gray', linestyle='--', label='bot_ths')


# plot config
for ax, title, ymin, ymax in plot_config:
    ax.set_title(title)
    ax.set_ylabel(title)
    ax.set_xlabel('timestamp')
    ax.set_xlim(0, WINDOW_SIZE_US)
    ax.set_ylim(ymin, ymax)
    ax.legend()

# text panels
n = len(ACTIVE_CHANNELS)
norm_text = {}
dist_text = {}
vel_text  = {}

for ax_t, text_dict in [
    (ax_norm_text, norm_text),
    (ax_dist_text, dist_text),
    (ax_vel_text,  vel_text),
]:
    ax_t.axis('off')
    ax_t.set_xlim(0, 1)
    ax_t.set_ylim(0, 1)
    for i, ch in enumerate(ACTIVE_CHANNELS):
        y = 1 - (i + 1) / (n + 1) # equal spacing based on number of channels selected
        text_dict[ch] = ax_t.text(
            0.05, y, '', fontsize=13, family='monospace', va='center'
        )

def update(frame):
    latest_time = None
    while ser.in_waiting:
        line = ser.readline().decode('utf-8').strip()
        try:
            parts = line.split(',')
            time = int(parts[0])
            ch   = int(parts[1])
            norm = float(parts[2])
            dist = float(parts[3])
            vel  = float(parts[4])
            latest_time = time
            if ch in ACTIVE_CHANNELS:
                ts_data[ch].append(time)
                norm_data[ch].append(norm)
                dist_data[ch].append(dist)
                vel_data[ch].append(vel)

                norm_lines[ch].set_data(ts_data[ch], norm_data[ch])
                dist_lines[ch].set_data(ts_data[ch], dist_data[ch])
                vel_lines[ch].set_data(ts_data[ch],   vel_data[ch])

                norm_text[ch].set_text(f'ch {ch:>2}: {norm:>7.2f}')
                dist_text[ch].set_text(f'ch {ch:>2}: {dist:>7.2f}')
                vel_text[ch].set_text(f'ch {ch:>2}: {vel:>7.3f}')
        except (ValueError, IndexError):
            print(f'[MALFORMED] {line}')
    if latest_time is not None:
        for ax, *_ in plot_config:
            ax.set_xlim(latest_time - WINDOW_SIZE_US, latest_time)

plt.tight_layout()
ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()