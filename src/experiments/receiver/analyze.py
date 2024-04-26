#!/usr/bin/env python

"""
Window size for the data to be analyzed (seconds)
"""
# window_size = 80
window_size = 15

"""
Window offset for the data to be analyzed (seconds)
"""
# window_offset = 0
window_offset = 14

"""
Tolerance for an edge to be considered a transition (relative to the mode edge frequency)
"""
edge_threshold = 0.5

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

# # Compute a rolling average over 7 samples
# df["bandwidth"] = df["bandwidth"].rolling(7).mean()

# # Iterpolate the data to regular intervals
df = df.resample("25ms").mean().interpolate()

# Convert to numpy array
raw_bandwidth = df["bandwidth"].values
raw_bandwidth_x = (df.index - df.index[0]).total_seconds()

# Normalize the signal
normalized_bandwidth = (raw_bandwidth - np.mean(raw_bandwidth)) / np.max(
    np.abs(raw_bandwidth)
)

# Threshold the signal
thresholded_bandwidth = np.sign(normalized_bandwidth)

# Take the derivative
derived_bandwidth = np.diff(thresholded_bandwidth)

# Find the edges that are above the thresholds
edges = np.where(np.abs(derived_bandwidth))[0]

# Extract the single most common edge frequency
edge_sample_frequencies = np.diff(edges)
mode_edge_sample_frequency = np.bincount(edge_sample_frequencies).argmax()

# Decode the data using differential manchester encoding (0 is transition, 1 is no transition)
bitstream = ""
bits = []
i = 0
while i < len(edges) - 1:
    # Compute the number of samples between edges
    samples_between_edges = edges[i + 1] - edges[i]

    # Check if the number of samples is correct for a 0 (within 1 * tolerance of the mode edge sample frequency)
    if abs(samples_between_edges - mode_edge_sample_frequency) <= (
        mode_edge_sample_frequency * edge_threshold
    ):
        # Update the bit stream
        bitstream += "0"

        # Update the bits
        bits.append({
            "x": raw_bandwidth_x[edges[i]],
            "bit": 0
        })

        # Skip the next edge
        i += 2

    # Check if the number of samples is correct for a 1 (within 2 * tolerance of the mode edge sample frequency)
    elif abs(samples_between_edges - mode_edge_sample_frequency * 2) <= (
        mode_edge_sample_frequency * edge_threshold
    ):
        # Update the bit stream
        bitstream += "1"

        # Update the bits
        bits.append({
            "x": raw_bandwidth_x[edges[i]],
            "bit": 1
        })

        # Advance to the next edge
        i += 1

    # Otherwise, the data is corrupted
    else:
        # Advance to the next edge
        i += 1

# Prepare the data for plotting
normalized_bandwidth_x = raw_bandwidth_x
normalized_bandwidth_y = normalized_bandwidth

thresholded_bandwidth_x = raw_bandwidth_x
thresholded_bandwidth_y = thresholded_bandwidth

derived_bandwidth_x = raw_bandwidth_x[1:]
derived_bandwidth_y = derived_bandwidth

edges_x = raw_bandwidth_x[edges]
edges_y = normalized_bandwidth_y[edges]

# Plot the data
plt.tight_layout()
fig, ax1 = plt.subplots(figsize=(10, 6))

ax1.plot(
    normalized_bandwidth_x,
    normalized_bandwidth_y,
    label="Normalized Bandwidth",
    color="tab:red",
)
ax1.plot(
    thresholded_bandwidth_x,
    thresholded_bandwidth_y,
    label="Thresholded Bandwidth",
    color="tab:green",
)
# ax1.plot(
#     derived_bandwidth_x,
#     derived_bandwidth_y,
#     label="Derived Bandwidth",
#     color="tab:blue",
# )

# Add the bit labels
for bit in bits:
    # Skip if the bit is not in the window
    if bit["x"] < window_offset or bit["x"] > window_offset + window_size:
        continue

    # Add the bit label
    ax1.text(
        bit["x"],
        0,
        str(bit["bit"]),
        horizontalalignment="center",
        verticalalignment="center",
        color="black",
        fontsize=12,
    )

# Set the graph limits
ax1.set_xlim(window_offset, window_offset + window_size)

# Set the graph labels
ax1.set_xlabel("Time (s)")
ax1.set_ylabel("Normalized Bandwidth")

# Set the graph legend
ax1.legend(loc="upper left")

# Save the plot as a PNG file
plt.savefig(join(__dir__, "graph.png"), dpi=300)

# Print the bit stream
print(f"Bits: {bitstream}")

# Convert the bit stream to its ASCII representation
ascii = ""
for i in range(0, len(bitstream), 8):
    ascii += chr(int(bitstream[i : i + 8], 2))

# Print the ASCII representation
print(f"ASCII: {ascii}")
