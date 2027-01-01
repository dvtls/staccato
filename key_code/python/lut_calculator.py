# calculates look-up table (LUT) for converting sensor readings to distance based on inverse square law approximation

import math
import numpy as np
import matplotlib.pyplot as plt

# equation:
# reading = -a/(distance-b)^2 + M
# https://www.desmos.com/calculator/n9dbpygezg

# tuned based off of F3

m = 1024        # max sensor reading
a = 356422.826  # curve scaler
b = -13.34152   # x offset
max_dist = 100   # cap any distance readings that are outside of what is physically possible
breakpoint = -a/(max_dist-b) ** 2 + m

def fn(reading):
    if reading < breakpoint:
        return math.sqrt(a / (m - reading)) + b
    else:
        return max_dist
    
readings = np.arange(0, 1024) # 1D array of values 0-1023
values = [fn(r) for r in readings]

chunk_size = 15
chunks = [values[i:i+chunk_size] for i in range(0, len(values), chunk_size)]
lines = [", ".join(f"{v:.6f}f" for v in chunk) for chunk in chunks]
print("{\n" + ",\n  ".join(lines) + "\n}")

plt.plot(readings, values)
plt.xlabel('reading')
plt.ylabel('distance (mm)')
plt.show()

