/**
 * @file Sleep benchmark
 * @details Run with `./build/sleep <mode (one of for or until)> <iterations> <duration in nanoseconds>` (e.g.: for mode, 32 iterations, and 1 second each: `./build/sleep for 32 1000000000`)
 */

#define FOR_MODE "for"
#define UNTIL_MODE "until"

#include <cmath>
#include <cstddef>
#include <iostream>

#include "precise_sleep.hpp"

int main(int argc, char **argv)
{
  // Print usage
  if (argc != 4)
  {
    std::cerr << "Usage: " << argv[0] << " <mode (one of for or until)> <iterations> <duration in nanoseconds>" << std::endl;
    return 1;
  }

  // Parse arguments
  std::string mode = argv[1];
  std::size_t iterations = strtoul(argv[2], nullptr, 0);
  std::size_t rawDuration = strtoul(argv[3], nullptr, 0);

  // Validate arguments
  if ((mode != FOR_MODE && mode != UNTIL_MODE) || iterations == 0 || rawDuration == 0)
  {
    std::cerr << "Invalid arguments" << std::endl;
    return 1;
  }

  auto desiredDuration = std::chrono::nanoseconds(rawDuration);

  // Print the header
  std::cout << "iteration,error" << std::endl;

  // Run
  double *errors = new double[iterations];

  for (std::size_t iteration = 0; iteration < iterations; iteration++)
  {
    // Sleep
    auto errorDuration = mode == FOR_MODE ? precise_sleep::sleep_for(desiredDuration) : precise_sleep::sleep_until(std::chrono::steady_clock::now() + desiredDuration);
    std::size_t error = std::abs(std::chrono::duration_cast<std::chrono::nanoseconds>(errorDuration).count());

    // Print the error
    std::cout << iteration << "," << error << std::endl;

    // Save the error
    errors[iteration] = static_cast<double>(error);
  }

  // Compute statistics
  double mean = 0;
  double min = errors[0];
  double max = errors[0];

  for (std::size_t iteration = 0; iteration < iterations; iteration++)
  {
    // Update the mean
    mean += errors[iteration];

    // Update the minimum
    if (errors[iteration] < min)
    {
      min = errors[iteration];
    }

    // Update the maximum
    if (errors[iteration] > max)
    {
      max = errors[iteration];
    }
  }

  // Compute the mean
  mean /= static_cast<double>(iterations);

  // Compute the standard deviation
  double stddev = 0;

  for (std::size_t iteration = 0; iteration < iterations; iteration++)
  {
    // Update the standard deviation
    stddev += (errors[iteration] - mean) * (errors[iteration] - mean) / (static_cast<double>(iterations) - 1);
  }

  // Compute the standard deviation
  stddev = std::sqrt(stddev);

  // Print statistics
  std::cerr << "Mean error: " << mean << " ns" << std::endl;
  std::cerr << "Min error: " << min << " ns" << std::endl;
  std::cerr << "Max error: " << max << " ns" << std::endl;
  std::cerr << "Stddev error: " << stddev << " ns" << std::endl;

  // Cleanup
  delete[] errors;

  return 0;
}
