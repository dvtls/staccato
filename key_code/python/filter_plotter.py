# PRINT STATEMENT:
# printf("%d,%d,%d\n", point.localAdrs, point.reading, key.getLastProcessed());

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
MAX_POINTS = 5000

ACTIVE_CHANNELS = [1, 2, 3, 4]

ser = serial.Serial(PORT, BAUD)

fig, axes = plt.subplots(2, 2, figsize=(14, 8), width_ratios=[3, 1])
ax_raw, ax_raw_text   = axes[0]
ax_filtered, ax_filtered_text = axes[1]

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

# --- Text panels: one vertical column per side, up to 12 channels ---
n = len(ACTIVE_CHANNELS) + 1
raw_text = {}
filtered_text = {}

for ax_t, text_dict, label in [
    (ax_raw_text, raw_text, 'raw'),
    (ax_filtered_text, filtered_text, 'filt'),
]:
    ax_t.axis('off')
    ax_t.set_xlim(0, 1)
    ax_t.set_ylim(0, 1)
    for i, ch in enumerate(ACTIVE_CHANNELS):
        y = 1 - (i + 1) / n
        text_dict[ch] = ax_t.text(
            0.05, y, '', fontsize=10, family='monospace', va='center'
        )

def update(frame):
    while ser.in_waiting:
        line = ser.readline().decode('utf-8').strip()
        try:
            parts = line.split(',')
            ch   = int(parts[0])
            raw  = int(parts[1])
            norm = float(parts[2])
            dist = float(parts[3])
            vel  = float(parts[4])
            if ch in ACTIVE_CHANNELS:
                raw_data[ch].append(raw)
                filter_data[ch].append(norm)
                raw_lines[ch].set_data(range(len(raw_data[ch])), raw_data[ch])
                filter_lines[ch].set_data(range(len(filter_data[ch])), filter_data[ch])

                raw_text[ch].set_text(f'ch {ch:>2}: {raw:>5}')
                filtered_text[ch].set_text(f'ch {ch:>2}: {norm:>7.2f}')
        except (ValueError, IndexError):
            print(f'[MALFORMED] {line}')


plt.tight_layout()
ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()