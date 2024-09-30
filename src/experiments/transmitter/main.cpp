/**
 * @file Standalone transmitter
 * @details Run with `./build/transmitter <mode (one of read, write, or copy)> <non temporal> <parallelism (0 for all cores)> <warmup iterations> <buffer size in bytes> <message>` (e.g.: copy mode, non temporal, all cores, 32 warmup iterations, 1 GiB buffer, and "Hello, world": `./build/transmitter copy true 0 32 1073741824 "Hello, world"`)
 */

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <omp.h>
#include <string>
#include <thread>
#include <vector>

#include "contention_generator.hpp"

int main(int argc, char **argv)
{
  // Print usage
  if (argc != 7)
  {
    std::cerr << "Usage: " << argv[0] << " <mode (one of read, write, or copy)> <non temporal> <parallelism (0 for all cores)> <warmup iterations> <buffer size in bytes> <message>" << std::endl;
    return 1;
  }

  // Parse arguments
  covert_channel::contention_mode mode = covert_channel::contention_mode(argv[1]);
  bool nonTemporal = std::string(argv[2]) == "true";
  std::size_t parallelism = strtoul(argv[3], nullptr, 0);
  std::size_t warmupIterations = strtoul(argv[4], nullptr, 0);
  std::size_t bufferSize = strtoul(argv[5], nullptr, 0);
  std::string message = argv[6];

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

  // Encode the message differential manchester encoding (0 is transition, 1 is no transition)
  std::vector<bool> encoded;
  encoded.reserve(message.size() * 8 * 2);

  bool last = false;

  for (char c : message)
  {
    for (int i = 7; i >= 0; i--)
    {
      // Logic high
      if ((c >> i) & 1)
      {
        // No transition
        encoded.push_back(!last);
        encoded.push_back(!last);

        // Invert the last state
        last = !last;
      }
      // Logic low
      else
      {
        // Transition
        encoded.push_back(!last);
        encoded.push_back(last);

        // Keep the last state
        last = last;
      }
    }
  }

  // Initialize the contention generator
  covert_channel::contention_generator generator(parallelism, bufferSize);

  // Warm up
  double averageBandwidth = 0.0;

  for (std::size_t iteration = 0; iteration < warmupIterations; iteration++)
  {
    // Run
    averageBandwidth += generator.run(mode, nonTemporal);
  }
  averageBandwidth /= static_cast<double>(warmupIterations);

  // Calculate the sleep duration (in nanoseconds) based on the average bandwidth
  int64_t sleepDuration = static_cast<int64_t>(1.0 / averageBandwidth * 1e9);

  // Transmit the message
  for (bool high : encoded)
  {
    auto t0 = std::chrono::steady_clock::now();

    // Transmit high
    if (high)
    {
      generator.run(mode, nonTemporal);
    }
    // Transmit low
    else
    {
      std::this_thread::sleep_for(std::chrono::nanoseconds(sleepDuration));
    }

    auto t1 = std::chrono::steady_clock::now();

    // Update the blank duration
    sleepDuration = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();

    // Log
    std::cerr << (high ? "High" : "Low") << " for " << sleepDuration << " ns" << std::endl;
  }

  return 0;
}
