/**
 * @file Standalone receiver
 * @details Run with `./build/receiver <mode (one of read, write, or copy)> <non temporal> <parallelism (0 for all cores)> <warmup iterations> <run iterations> <buffer size in bytes>` (e.g.: copy mode, non temporal, all cores, 32 warmup iterations, 64 run iterations, and 1 GiB buffer: `./build/receiver copy true 0 32 64 1073741824`)
 */

#include <chrono>
#include <cmath>
#include <cstdbool>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <omp.h>
#include <string>

#include "contention_generator.hpp"

int main(int argc, char **argv)
{
  // Print usage
  if (argc != 7)
  {
    std::cerr << "Usage: " << argv[0] << " <mode (one of read, write, or copy)> <non temporal> <parallelism (0 for all cores)> <warmup iterations> <run iterations> <buffer size in bytes>" << std::endl;
    return 1;
  }

  // Parse arguments
  covert_channel::contention_mode mode = covert_channel::contention_mode(argv[1]);
  bool nonTemporal = std::string(argv[2]) == "true";
  std::size_t parallelism = strtoul(argv[3], nullptr, 0);
  std::size_t warmupIterations = strtoul(argv[4], nullptr, 0);
  std::size_t runIterations = strtoul(argv[5], nullptr, 0);
  std::size_t bufferSize = strtoul(argv[6], nullptr, 0);

  // Validate arguments
  if (runIterations == 0 || bufferSize == 0)
  {
    std::cerr << "Invalid arguments" << std::endl;
    return 1;
  }

  // Set the parallelism
  if (parallelism == 0)
  {
    parallelism = omp_get_max_threads();
  }

  // Initialize the contention generator
  covert_channel::contention_generator generator(parallelism, bufferSize);

  // Print the header
  std::cout << "type,bandwidth,time" << std::endl;

  // Warm up
  for (std::size_t iteration = 0; iteration < warmupIterations; iteration++)
  {
    // Get the time
    int64_t time = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();

    // Run
    double bandwidth = generator.run(mode, nonTemporal);

    // Print the result
    std::cout << "warmup," << bandwidth << "," << time << std::endl;
  }

  // Run
  double *bandwidths = new double[runIterations];

  for (std::size_t iteration = 0; iteration < runIterations; iteration++)
  {
    // Get the time
    int64_t time = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();

    // Run
    double bandwidth = generator.run(mode, nonTemporal);

    // Save the result
    bandwidths[iteration] = bandwidth;

    // Print the result
    std::cout << "run," << bandwidth << "," << time << std::endl;
  }

  // Compute statistics
  double mean = 0;
  double min = bandwidths[0];
  double max = bandwidths[0];
  double stddev = 0;

  for (std::size_t iteration = 0; iteration < runIterations; iteration++)
  {
    // Update the mean
    mean += bandwidths[iteration];

    // Update the minimum
    if (bandwidths[iteration] < min)
    {
      min = bandwidths[iteration];
    }

    // Update the maximum
    if (bandwidths[iteration] > max)
    {
      max = bandwidths[iteration];
    }
  }

  // Compute the mean
  mean /= static_cast<double>(runIterations);

  for (std::size_t iteration = 0; iteration < runIterations; iteration++)
  {
    // Update the standard deviation
    stddev += (bandwidths[iteration] - mean) * (bandwidths[iteration] - mean) / (static_cast<double>(runIterations) - 1);
  }

  // Compute the standard deviation
  stddev = std::sqrt(stddev);

  // Print statistics
  std::cerr << "Mean: " << mean << " GB/s" << std::endl;
  std::cerr << "Min: " << min << " GB/s" << std::endl;
  std::cerr << "Max: " << max << " GB/s" << std::endl;
  std::cerr << "Stddev: " << stddev << " GB/s" << std::endl;

  // Cleanup
  delete[] bandwidths;

  return 0;
}
