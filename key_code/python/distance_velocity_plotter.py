import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
MAX_POINTS = 5000

ACTIVE_CHANNELS = [1, 2, 3, 4]

ser = serial.Serial(PORT, BAUD)

fig, axes = plt.subplots(3, 2, figsize=(14, 12), width_ratios=[3, 1])
(ax_norm, ax_norm_text), (ax_dist, ax_dist_text), (ax_vel, ax_vel_text) = axes

plot_config = [
    (ax_norm, 'Processed', 0,   1024  ),
    (ax_dist, 'Distance',  0,   50    ),
    (ax_vel,  'Velocity',  -500,  500 ),
]

norm_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
dist_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
vel_data  = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }

norm_lines = { ch: ax_norm.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
dist_lines = { ch: ax_dist.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
vel_lines  = { ch: ax_vel.plot ([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }

ax_dist.axhline(7.5, color='gray', linestyle='--', label='threshold')

for ax, title, ymin, ymax in plot_config:
    ax.set_title(title)
    ax.set_ylabel(title)
    ax.set_xlabel('points')
    ax.set_xlim(0, MAX_POINTS)
    ax.set_ylim(ymin, ymax)
    ax.legend()

# --- Text panels: one vertical column of channel values per plot ---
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
        y = 1 - (i + 1) / (n + 1)
        text_dict[ch] = ax_t.text(
            0.05, y, '', fontsize=13, family='monospace', va='center'
        )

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
            state = int(parts[5])

            if ch in ACTIVE_CHANNELS:
                norm_data[ch].append(norm)
                dist_data[ch].append(dist)
                vel_data[ch].append(vel)

                norm_lines[ch].set_data(range(len(norm_data[ch])), norm_data[ch])
                dist_lines[ch].set_data(range(len(dist_data[ch])), dist_data[ch])
                vel_lines[ch].set_data(range(len(vel_data[ch])),   vel_data[ch])

                norm_text[ch].set_text(f'ch {ch:>2}: {norm:>7.2f}, {state:>1}')
                dist_text[ch].set_text(f'ch {ch:>2}: {dist:>7.2f}')
                vel_text[ch].set_text(f'ch {ch:>2}: {vel:>7.3f}')
        except (ValueError, IndexError):
            print(f'[MALFORMED] {line}')

plt.tight_layout()
ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()