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
#include <fstream>
#include <iomanip>

#include "/home/izengin/Desktop/covert-channel/src/lib/contention_generator.hpp"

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

  //weiting: collect initial time and declare time_point T1 and T2
  auto T0 = std::chrono::steady_clock::now();
  std::chrono::time_point<std::chrono::system_clock> T1,T2;
  // std::vector<std::chrono::steady_clock::duration> elapsed_time1;
  // std::vector<std::chrono::steady_clock::duration> elapsed_time0;
  std::vector<std::chrono::system_clock::time_point> now_time1;
  std::vector<std::chrono::system_clock::time_point> now_time0;
  std::vector<std::chrono::system_clock::time_point> finish_time;

  // Transmit the message
  for (bool high : encoded)
  {
    auto t0 = std::chrono::steady_clock::now();
    
    // Transmit high
    if (high)
    {
      //weiting: collect time when "1" starts
      T1 = std::chrono::system_clock::now();
      generator.run(mode, nonTemporal);
    }
    // Transmit low
    else
    {
      //weiting: collect time when "0" starts
      T2 = std::chrono::system_clock::now();
      std::this_thread::sleep_for(std::chrono::nanoseconds(sleepDuration));
    }

    auto t1 = std::chrono::steady_clock::now();

    // Update the blank duration
    sleepDuration = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();

    //weiting: calculate the time difference and save in a file
    // elapsed_time1.push_back(T1-T0);
    // elapsed_time0.push_back(T2-T0);
    now_time1.push_back(T1);
    now_time0.push_back(T2);

    auto endTime = std::chrono::system_clock::now();
    auto end_time_t = std::chrono::system_clock::to_time_t(endTime);
 
    //weiting: collect the endTime for both 0 and 1; the end time is always before the next bit is sent
    finish_time.push_back(endTime);

    // Log
    std::cerr << (high ? "High" : "Low") << " for " << sleepDuration << " ns" << std::endl;

    //weiting: save vector elaseped_time1 and elapsed_time0 to .txt file
  std::ofstream outfile1("/home/izengin/Desktop/current_reader/ones.txt"), outfile0("/home/izengin/Desktop/current_reader/zeros.txt"), finishfile(("/home/izengin/Desktop/current_reader/ends.txt"));
  if (!outfile1) {
      std::cerr << "Failed to open file for ones.\n";
      return 1;
  }
  for(const auto &d:now_time1){
    auto duration = d.time_since_epoch();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration - seconds);
 
    std::time_t time_t_part = std::chrono::system_clock::to_time_t(d);
    std::tm* tm_part = std::localtime(&time_t_part);
 
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm_part);
    outfile1 << buffer << "." << std::setfill('0') << std::setw(6) << micros.count() << "\n";
    //This is raw time
    //auto us1 = d.count();
    //this is for elapsed time
    //auto us1 = std::chrono::duration_cast<std::chrono::microseconds>(d).count();
   
  }
  outfile1.close();
 
  if (!outfile0) {
      std::cerr << "Failed to open file for zeros.\n";
      return 1;
  }
  for(const auto d:now_time0){
    auto duration = d.time_since_epoch();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration - seconds);
 
    std::time_t time_t_part = std::chrono::system_clock::to_time_t(d);
    std::tm* tm_part = std::localtime(&time_t_part);
 
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm_part);
    outfile0 << buffer << "." << std::setfill('0') << std::setw(6) << micros.count() << "\n";
    //This is raw time
    //auto us1 = d.count();
    //this is for elapsed time
    //auto us1 = std::chrono::duration_cast<std::chrono::microseconds>(d).count();
  }
  outfile0.close();
 
 
 
  if (!finishfile) {
      std::cerr << "Failed to open file for ends.\n";
      return 1;
  }
  for(const auto d:finish_time){
    auto duration = d.time_since_epoch();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration - seconds);
 
    std::time_t time_t_part = std::chrono::system_clock::to_time_t(d);
    std::tm* tm_part = std::localtime(&time_t_part);
 
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm_part);
    finishfile << buffer << "." << std::setfill('0') << std::setw(6) << micros.count() << "\n";
    //This is raw time
    //auto us1 = d.count();
    //this is for elapsed time
    //auto us1 = std::chrono::duration_cast<std::chrono::microseconds>(d).count();
  }
  outfile0.close();
 
  std::cerr << "Hola me llamo weiting";

  }

  return 0;
}
