import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

PORT = '/dev/tty.usbmodem101'
BAUD = 115200
WINDOW_SIZE_US = 5 * 1000 * 1000  # 5 sec
SAMPLE_HZ = 1000
MAX_POINTS = int(WINDOW_SIZE_US / (1000 * 1000) * SAMPLE_HZ)

ACTIVE_CHANNELS = [5, 6, 7, 8, 9, 10, 11]

ser = serial.Serial(PORT, BAUD)

# setting up data buffers for each type of data (always collected, regardless of what's shown)
ts_data   = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
norm_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
dist_data = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }
vel_data  = { ch: deque(maxlen=MAX_POINTS) for ch in ACTIVE_CHANNELS }

# definition of the 3 selectable views
VIEWS = [
    {
        'name': 'Processed',
        'data': norm_data,
        'ymin': 0, 'ymax': 1024,
        'fmt': '{:>7.2f}',
        'thresholds': [],
    },
    {
        'name': 'Distance',
        'data': dist_data,
        'ymin': 0, 'ymax': 30,
        'fmt': '{:>7.2f}',
        'thresholds': [(12, 'up_ths'), (8, 'bot_ths')],
    },
    {
        'name': 'Velocity',
        'data': vel_data,
        'ymin': -128, 'ymax': 128,
        'fmt': '{:>7.3f}',
        'thresholds': [],
    },
]

current_view = 0

fig, ax_plot = plt.subplots(1, 1, figsize=(16, 9))

lines = {}

n = len(ACTIVE_CHANNELS)


def setup_view(idx):
    """(Re)build the plot axis for the selected view."""
    global lines

    view = VIEWS[idx]

    ax_plot.clear()
    lines = { ch: ax_plot.plot([], [], label=f'ch {ch}')[0] for ch in ACTIVE_CHANNELS }
    for ch in ACTIVE_CHANNELS:
        lines[ch].set_data(ts_data[ch], view['data'][ch])

    for y, label in view['thresholds']:
        ax_plot.axhline(y, color='gray', linestyle='--', label=label)

    ax_plot.set_title(f"{view['name']}") # (1/2/3 or \u2190/\u2192 to switch)
    ax_plot.set_ylabel(view['name'])
    ax_plot.set_xlabel('timestamp')
    ax_plot.set_xlim(0, WINDOW_SIZE_US)
    ax_plot.set_ylim(view['ymin'], view['ymax'])
    ax_plot.legend(loc='upper left')

    fig.canvas.draw_idle()


def on_key(event):
    global current_view
    if event.key in ('1', '2', '3'):
        current_view = int(event.key) - 1
    elif event.key == 'right':
        current_view = (current_view + 1) % len(VIEWS)
    elif event.key == 'left':
        current_view = (current_view - 1) % len(VIEWS)
    else:
        return
    setup_view(current_view)


fig.canvas.mpl_connect('key_press_event', on_key)
setup_view(current_view)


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
        except (ValueError, IndexError):
            print(f'[MALFORMED] {line}')

    # only update the graph that's currently on screen
    view = VIEWS[current_view]
    for ch in ACTIVE_CHANNELS:
        if ch in lines:
            lines[ch].set_data(ts_data[ch], view['data'][ch])

    if latest_time is not None:
        ax_plot.set_xlim(latest_time - WINDOW_SIZE_US, latest_time)


plt.tight_layout()
ani = animation.FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.show()

ser.close()