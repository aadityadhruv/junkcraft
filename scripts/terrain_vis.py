import matplotlib.pyplot as plt
import numpy as np
import ctypes
from matplotlib.ticker import LinearLocator
import argparse
from concurrent.futures import ThreadPoolExecutor

parser = argparse.ArgumentParser()
parser.add_argument("--chunks", type=int, default=16, help="Number of chunks (default: 16)")

args = parser.parse_args()


random = ctypes.CDLL('./librandom.so')
random.noise_terrain.argtypes = (ctypes.c_float, ctypes.c_float)
random.noise_terrain.restype = ctypes.c_float


chunk_width = 16;
num_chunks = args.chunks;

fig, ax = plt.subplots(subplot_kw={"projection": "3d"}, figsize=(8, 6))

# Make data.

arr = range(0, chunk_width*num_chunks)
X = np.array(arr)
Y = np.array(arr)
X, Y = np.meshgrid(X, Y)
Z = []


def calc(x):
    return [
        random.noise_terrain(ctypes.c_float(x), ctypes.c_float(y))
        for y in arr
    ]

with ThreadPoolExecutor(max_workers=8) as executor:
    Z = np.array(list(executor.map(calc, arr)), dtype=np.float32)


Z =  Z.reshape(chunk_width*num_chunks, chunk_width*num_chunks)

colors = [
    (0.00, "#123B68"),  # Deep ocean
    (0.15, "#287DA5"),  # Shallow water
    (0.20, "#D2C49A"),  # Beach / coastline
    (0.30, "#789B50"),  # Lowlands
    (0.45, "#547D38"),  # Plains
    (0.60, "#82965B"),  # High plains
    (0.70, "#A99C7D"),  # Rocky terrain
    (0.80, "#E0E0D5"),  # Snow transition
    (1.00, "#FFFFFF"),  # Snow peaks
]
from matplotlib.colors import LinearSegmentedColormap, Normalize
earth_cmap = LinearSegmentedColormap.from_list("earth_custom", colors, N=256)

# Plot the surface.
surf = ax.plot_surface(X, Y, Z, cmap=earth_cmap, linewidth=0, antialiased=False, shade=True, vmin=0.0, vmax=1.0)

# Customize the z axis.
ax.view_init(elev=90, azim=-90)
ax.set_zlim(0.0, 1.00)
# ax.zaxis.set_major_locator(LinearLocator(10))
# A StrMethodFormatter is used automatically
ax.zaxis.set_major_formatter('{x:.02f}')
# Add a color bar which maps values to colors.
# fig.colorbar(surf, shrink=0.5, aspect=5)

plt.show()
