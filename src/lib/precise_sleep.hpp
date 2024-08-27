/**
 * @file Precise sleep header
 * @see https://blog.bearcats.nl/perfect-sleep-function/
 */

#pragma once

#include <chrono>
#include <cmath>
#include <cstddef>

/**
 * @brief Scheduler maximum period (in nanoseconds)
 *
 * This should be equal to the `sysctl_sched_latency` value in the kernel
 */
#define PRECISE_SLEEP_SCHEDULER_MAX_PERIOD 6 * 1000 * 1000

/**
 * @brief Tolerance for precise sleep (in nanoseconds)
 *
 * This should be orders of magnitude smaller than the scheduler maximum period
 */
#define PRECISE_SLEEP_TOLERANCE 2 * 1000

/**
 * @brief Precise sleep namespace
 */
namespace precise_sleep
{
  /**
   * @brief Sleep for a precise duration
   * @param duration Duration to sleep for
   * @return Actual time slept
   */
  std::chrono::nanoseconds precise_sleep(std::chrono::nanoseconds duration);
} // namespace precise_sleep
