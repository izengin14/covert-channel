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

# Convert the time from nanoseconds to seconds
df['time'] = df['time'] - df['time'].min()
df['time'] = df['time'] / 1e9

# Prepare the data
x_values = df['time']
y_values = df['bandwidth']

# Plotting
plt.figure(figsize=(10, 6))

plt.plot(x_values, y_values, label='Sensed Bandwidth')

plt.ylim(ymin=0)

plt.xlabel('Time (s)')
plt.ylabel('Bandwidth (GB/s)')

plt.title('Bandwidth over time')
plt.grid(True)
plt.legend()

# Save the plot as a PNG file
plt.savefig(join(__dir__, 'graph.png'))
