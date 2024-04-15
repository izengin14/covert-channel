/**
 * @file Bandwidth tester playground
 */

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>

#include "bandwidth_tester.hpp"

int main(int argc, char **argv)
{
  // Print usage
  if (argc != 4)
  {
    std::cerr << "Usage: " << argv[0] << " <warmup iterations> <run iterations> <buffer size in bytes>" << std::endl;
    return 1;
  }

  // Parse arguments
  std::size_t warmupIterations = strtoul(argv[1], NULL, 0);
  std::size_t runIterations = strtoul(argv[2], NULL, 0);
  std::size_t bufferSize = strtoul(argv[3], NULL, 0);

  // Validate arguments
  if (warmupIterations < 0 || runIterations <= 0 || bufferSize <= 0)
  {
    std::cerr << "Invalid arguments" << std::endl;
    return 1;
  }

  // Initialize the tester
  bandwidth_tester::tester tester(bufferSize);

  // Warm up
  for (std::size_t iteration = 0; iteration < warmupIterations; iteration++)
  {
    // Run
    double bandwidth = tester.run(bandwidth_tester::test_mode::WRITE);

    // Print the result
    std::cout << "[Warmup] Bandwidth: " << bandwidth << " GB/s" << std::endl;
  }

  // Run
  double *bandwidths = new double[runIterations];
  for (std::size_t iteration = 0; iteration < runIterations; iteration++)
  {
    // Run
    double bandwidth = tester.run(bandwidth_tester::test_mode::WRITE);

    // Save the result
    bandwidths[iteration] = bandwidth;

    // Print the result
    std::cout << "[Run] Bandwidth: " << bandwidth << " GB/s" << std::endl;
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
  mean /= runIterations;

  for (std::size_t iteration = 0; iteration < runIterations; iteration++)
  {
    // Update the standard deviation
    stddev += (bandwidths[iteration] - mean) * (bandwidths[iteration] - mean) / (runIterations - 1);
  }

  // Compute the standard deviation
  stddev = std::sqrt(stddev);

  // Print statistics
  std::cout << "Mean: " << mean << " GB/s" << std::endl;
  std::cout << "Min: " << min << " GB/s" << std::endl;
  std::cout << "Max: " << max << " GB/s" << std::endl;
  std::cout << "Stddev: " << stddev << " GB/s" << std::endl;

  // Cleanup
  delete[] bandwidths;

  return 0;
}