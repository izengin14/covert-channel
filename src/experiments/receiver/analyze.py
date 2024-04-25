#!/usr/bin/env python

from os.path import dirname, join, realpath
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

# Get the directory of the script
__dir__ = dirname(realpath(__file__))

# Read the CSV file into a DataFrame
df = pd.read_csv(join(__dir__, "bandwidth.csv"))
df["time"] = pd.to_datetime(df["time"], unit="ns")
df.set_index("time", inplace=True)

# Filter out nan values
df.dropna(inplace=True)

# Filter out warmup runs
df = df[df["type"] != "warmup"]
df.drop(columns=["type"], inplace=True)

# Compute a rolling average over 7 samples
df["bandwidth"] = df["bandwidth"].rolling(7).mean()

# Keep only the middle 10%
keep = 0.1
start = int(len(df) * (1 - keep) / 2)
end = int(len(df) * (1 + keep) / 2)
df = df[start:end]

# Iterpolate the data to regular intervals
df = df.resample("100ms").mean().interpolate()

# Convert to numpy array
raw_bandwidth = df["bandwidth"].values

# Normalize the signal
normalized_bandwidth = raw_bandwidth - np.mean(raw_bandwidth)

# Take the derivative
derived_bandwidth = np.diff(normalized_bandwidth)

# Detect edges
edges = np.where(np.diff(np.sign(derived_bandwidth)))[0]

# Prepare the data for plotting
x_values = (df.index - df.index[0]).total_seconds()
y_values = df["bandwidth"].values

# Set up the plot
plt.tight_layout()
fig, ax1 = plt.subplots(figsize=(10, 6))

# Plot the bandwidth
ax1.plot(x_values, y_values, label="Received Bandwidth", color="tab:blue")
ax1.set_xlabel("Elapsed Time (s)")
ax1.set_ylabel("Bandwidth (GB/s)")

# Plot the edges
ax2 = ax1.twinx()
ax2.plot(x_values[edges], y_values[edges], label="Edges", color="tab:red", marker="o", linestyle="None")
ax2.set_ylabel("Edges")

# Plot the derivative
ax3 = ax1.twinx()
ax3.spines["right"].set_position(("axes", 1.2))
ax3.plot(x_values[1:], np.diff(np.sign(derived_bandwidth)), label="Derivative", color="tab:green")
ax3.set_ylabel("Derivative")

# Legend
ax1.legend(loc="upper left")
ax2.legend(loc="upper right")
ax3.legend(loc="lower right")

# Save the plot as a PNG file
plt.savefig(join(__dir__, "graph.png"), dpi=300)

# Align and sample the signal, producing a binary stream (Differential Manchester encoding)
binary = ""
for i in range(0, len(edges), 2):
    if derived_bandwidth[edges[i]] > 0:
        binary += "01"
    else:
        binary += "10"

# Print the binary stream
print(f"Binary: {binary}")

# Convert the bit stream to its ASCII representation
ascii = ""
for i in range(0, len(binary), 8):
    ascii += chr(int(binary[i:i+8], 2))

# Print the ASCII representation
print(f"ASCII: {ascii}")
