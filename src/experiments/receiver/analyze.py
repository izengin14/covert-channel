#!/usr/bin/env python

"""
The number of samples per bit after resampling
"""
samples_per_bit = 9

"""
The number of samples per bit tolerance (on either side of the expected value)

This should be less than half of the number of samples per bit
"""
samples_per_bit_tolerance = 3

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

# Window the data to a specific range
df = df.iloc[int(0.4 * len(df)) : int(0.7 * len(df))]

# Iterpolate the data to regular intervals
df = df.resample("100ms").mean().interpolate()

# Convert to numpy array
raw_bandwidth = df["bandwidth"].values

# Normalize the signal
normalized_bandwidth = raw_bandwidth - np.mean(raw_bandwidth)

# Take the derivative
derived_bandwidth = np.diff(normalized_bandwidth)
stddev_derived_bandwidth = np.std(derived_bandwidth)

# Detect relative extrema
extrema = np.where(np.diff(np.sign(derived_bandwidth)))[0]

# Manually add the first and last sample as extrema if not already present
if extrema[0] != 0:
    extrema = np.insert(extrema, 0, 0)

if extrema[-1] != len(df) - 1:
    extrema = np.append(extrema, len(df) - 1)

extrema = (extrema + 1).clip(0, len(df) - 1)

# Prepare the data for plotting
bandwidth_x = (df.index - df.index[0]).total_seconds()
bandwidth_y = df["bandwidth"].values
extrema_x = bandwidth_x[extrema]
extrema_y = bandwidth_y[extrema]

# Set up the plot
plt.tight_layout()
fig, ax1 = plt.subplots(figsize=(10, 6))

# Plot the bandwidth and extrema
ax1.plot(
    bandwidth_x, bandwidth_y, label="Received Bandwidth", color="tab:blue", marker="o"
)
ax1.plot(
    extrema_x, extrema_y, label="Extrema", color="tab:red", marker="o", linestyle="None"
)
ax1.set_xlabel("Elapsed Time (s)")
ax1.set_ylabel("Bandwidth (GB/s)")

# Plot the derivative
ax2 = ax1.twinx()
ax2.plot(
    bandwidth_x[1:], derived_bandwidth, label="Derivative", color="tab:green", marker="o"
)
ax2.set_ylabel("Derivative of Bandwidth (GB/s)")

# Legend
ax1.legend(loc="upper left")
ax2.legend(loc="upper right")

# Save the plot as a PNG file
plt.savefig(join(__dir__, "graph.png"), dpi=300)

# Decode the data using differential manchester encoding (0 is transition, 1 is no transition)
binary = ""
i = 0
while i < len(extrema) - 1:
    # Compute the number of samples between extrema
    samples = extrema[i + 1] - extrema[i]

    # Check if the number of samples is within the tolerance for a 0
    if abs(samples - samples_per_bit / 2) <= samples_per_bit_tolerance / 2:
        # Transition
        binary += "0"
        i += 2

    # Check if the number of samples is within the tolerance for a 1
    elif abs(samples - samples_per_bit) <= samples_per_bit_tolerance:
        # No transition
        binary += "1"
        i += 1

    # Otherwise, the number of samples is invalid (noise
    else:
        # Skip the current sample
        i += 1

# Print the binary stream
print(f"Binary: {binary}")

# Convert the bit stream to its ASCII representation
ascii = ""
for i in range(0, len(binary), 8):
    ascii += chr(int(binary[i : i + 8], 2))

# Print the ASCII representation
print(f"ASCII: {ascii}")
