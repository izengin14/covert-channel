#!/usr/bin/env python

from os.path import dirname, join, realpath
import matplotlib.pyplot as plt
import pandas as pd

# Get the directory of the script
__dir__ = dirname(realpath(__file__))

# Read the CSV file into a DataFrame
df = pd.read_csv(join(__dir__, 'bandwidth.csv'))

# Filter out warmup runs
df = df[df['type'] != 'warmup']

# Compute a rolling average over 7 samples
df['bandwidth'] = df['bandwidth'].rolling(7).mean()

# Trim the first and last 30% of the remaining samples
trim = int(len(df) * 0.3)
df = df[trim:-trim]

# Convert the time from nanoseconds to seconds
df['time'] = df['time'] - df['time'].min()
df['time'] = df['time'] / 1e9

# Prepare the data
x_values = df['time']
y_values = df['bandwidth']

# Plotting
plt.figure(figsize=(10, 6))

plt.plot(x_values, y_values, label='Received Bandwidth')

plt.xlim(xmin=0)
plt.ylim(ymin=0)

plt.xlabel('Elapsed Time (s)')
plt.ylabel('Bandwidth (GB/s)')

plt.suptitle('Bandwidth Over Time', fontsize=16)
plt.title('Transmitter: CPU, Transmitter Buffer Size: 1 GiB, Receiver: CPU, Receiver Buffer Size: 100 MiB', fontsize=10)
plt.grid(True)
plt.legend()

# Save the plot as a PNG file
plt.savefig(join(__dir__, 'graph.png'), dpi=300)
