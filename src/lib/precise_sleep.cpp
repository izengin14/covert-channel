/**
 * @file Precise sleep implementation
 * @see https://blog.bearcats.nl/perfect-sleep-function/
 */

#include <thread>

#include "precise_sleep.hpp"

std::chrono::nanoseconds precise_sleep::precise_sleep(std::chrono::nanoseconds duration)
{
  // Calculate the start and end times
  auto beginTime = std::chrono::steady_clock::now();
  auto desiredEndTime = beginTime + duration;

  // Calculate the course sleep duration
  std::size_t rawCourseSleepDuration = static_cast<std::size_t>(floor(static_cast<double>(duration.count()) / static_cast<double>(PRECISE_SLEEP_SCHEDULER_MAX_PERIOD)) * PRECISE_SLEEP_SCHEDULER_MAX_PERIOD);
  auto courseSleepDuration = std::chrono::nanoseconds(rawCourseSleepDuration);

  // Sleep for the course duration
  std::this_thread::sleep_for(courseSleepDuration);

  // Spin wait until the precise time is reached
  while (std::chrono::steady_clock::now() < desiredEndTime)
  {
    // Do nothing
  }

  // Calculate the actual time slept
  auto actualEndTime = std::chrono::steady_clock::now();
  auto error = actualEndTime - beginTime;

  return error;
}
