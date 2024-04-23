/**
 * @file Standalone transmitter
 * @details Build by running `make` and run by running `./build/transmitter <mode (one of read, write, or copy)> <parallelism (0 for all cores)> <warmup iterations> <buffer size in bytes> <message>` (e.g.: copy mode, all cores, 32 warmup iterations, 1 GiB buffer, and "Hello, world": `./build/transmitter copy 0 32 1073741824 "Hello, world"`)
 */

#include <chrono>
#include <cstddef>
#include <iostream>
#include <omp.h>
#include <string>
#include <thread>
#include <vector>

#include "contention_generator.hpp"

int main(int argc, char **argv)
{
  // Print usage
  if (argc != 6)
  {
    std::cerr << "Usage: " << argv[0] << " <mode (one of read, write, or copy)> <parallelism (0 for all cores)> <warmup iterations> <buffer size in bytes> <message>" << std::endl;
    return 1;
  }

  // Parse arguments
  covert_channel::contention_mode mode = covert_channel::contention_mode(argv[1]);
  std::size_t parallelism = strtoul(argv[2], NULL, 0);
  std::size_t warmupIterations = strtoul(argv[3], NULL, 0);
  std::size_t bufferSize = strtoul(argv[4], NULL, 0);
  std::string message = argv[5];

  // Validate arguments
  if (bufferSize == 0 || message.empty())
  {
    std::cerr << "Invalid arguments" << std::endl;
    return 1;
  }

  // Set the parallelism
  if (parallelism == 0)
  {
    parallelism = omp_get_max_threads();
  }

  // Encode the message as a sequence of boolean values representing the binary representation of the message
  std::vector<bool> encoded;
  encoded.reserve(message.size() * 8);
  for (char c : message)
  {
    for (int i = 7; i >= 0; i--)
    {
      encoded.push_back((c >> i) & 1);
    }
  }

  // Initialize the contention generator
  covert_channel::contention_generator generator(parallelism, bufferSize);

  // Warm up
  double averageBandwidth = 0.0;
  for (std::size_t iteration = 0; iteration < warmupIterations; iteration++)
  {
    // Run
    averageBandwidth += generator.run(mode);
  }
  averageBandwidth /= static_cast<double>(warmupIterations);

  // Calculate the blank duration (in nanoseconds) based on the average bandwidth
  std::size_t blankDuration = static_cast<std::size_t>(1.0 / averageBandwidth * 1e9);

  // Transmit the message
  for (bool bit : encoded)
  {
    auto start = std::chrono::steady_clock::now();

    // Transmit high
    if (bit)
    {
      generator.run(mode);
    }
    // Transmit low
    else
    {
      std::this_thread::sleep_for(std::chrono::nanoseconds(blankDuration));
    }

    auto end = std::chrono::steady_clock::now();

    // Update the blank duration
    blankDuration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();

    // Log
    std::cerr << (bit ? "High" : "Low") << " for " << blankDuration << " ns" << std::endl;
  }

  return 0;
}
