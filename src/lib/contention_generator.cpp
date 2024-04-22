/**
 * @file Contention generator definition
 */

#include <chrono>
#include <iostream>
#include <locale>
#include <new>
#include <stdexcept>
#include <stdlib.h>

#include "contention_generator.hpp"

covert_channel::contention_mode::contention_mode(std::string mode)
{
  static const std::unordered_map<std::string, covert_channel::contention_mode::Value> string_to_contention_mode = {
      {"READ", covert_channel::contention_mode::Value::READ},
      {"WRITE", covert_channel::contention_mode::Value::WRITE},
      {"COPY", covert_channel::contention_mode::Value::COPY}};

  // Convert the mode to upper case
  std::string upper = mode;
  for (std::string::size_type i = 0; i < upper.length(); ++i)
  {
    upper[i] = std::toupper(upper[i], std::locale());
  }

  // Find the mode
  auto it = string_to_contention_mode.find(upper);
  if (it == string_to_contention_mode.end())
  {
    throw std::invalid_argument("Invalid contention mode");
  }

  this->value = it->second;
}

const std::string covert_channel::contention_mode::to_string()
{
  static const std::unordered_map<covert_channel::contention_mode::Value, std::string> contention_mode_to_string = {
      {covert_channel::contention_mode::Value::READ, "READ"},
      {covert_channel::contention_mode::Value::WRITE, "WRITE"},
      {covert_channel::contention_mode::Value::COPY, "COPY"}};

  return contention_mode_to_string.at(this->value);
}

covert_channel::contention_generator::contention_generator(std::size_t _bufferSize)
{
  // Validate parameters
  if (_bufferSize < alignment || _bufferSize % alignment != 0)
  {
    throw std::invalid_argument("Buffer size must be a positive integer multiple of the alignment");
  }

  // Update state
  this->bufferSize = _bufferSize;

  // Allocate the buffers
  this->bufferA = std::aligned_alloc(alignment, _bufferSize);
  if (this->bufferA == nullptr)
  {
    throw std::bad_alloc();
  }

  this->bufferB = std::aligned_alloc(alignment, _bufferSize);
  if (this->bufferB == nullptr)
  {
    throw std::bad_alloc();
  }
}

double covert_channel::contention_generator::run(covert_channel::contention_mode mode)
{
  auto start = std::chrono::steady_clock::now();

  vector_element_s *vectorBufferA = static_cast<vector_element_s *>(this->bufferA);
  vector_element_s *vectorBufferB = static_cast<vector_element_s *>(this->bufferB);

  // Generate contention
  switch (mode)
  {
  case covert_channel::contention_mode::Value::READ:
  {
#ifdef __AVX2__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__(
          "vmovntdqa %0, %%ymm0\n"
          "vmovntdqa %1, %%ymm0\n"
          "vmovntdqa %2, %%ymm0\n"
          "vmovntdqa %3, %%ymm0\n"
          "vmovntdqa %4, %%ymm0\n"
          "vmovntdqa %5, %%ymm0\n"
          "vmovntdqa %6, %%ymm0\n"
          "vmovntdqa %7, %%ymm0\n"
          "vmovntdqa %8, %%ymm0\n"
          "vmovntdqa %9, %%ymm0\n"
          "vmovntdqa %10, %%ymm0\n"
          "vmovntdqa %11, %%ymm0\n"
          "vmovntdqa %12, %%ymm0\n"
          "vmovntdqa %13, %%ymm0\n"
          "vmovntdqa %14, %%ymm0\n"
          "vmovntdqa %15, %%ymm0"
          : : "m"(vectorBufferA[i]),
              "m"(vectorBufferA[i + 1]),
              "m"(vectorBufferA[i + 2]),
              "m"(vectorBufferA[i + 3]),
              "m"(vectorBufferA[i + 4]),
              "m"(vectorBufferA[i + 5]),
              "m"(vectorBufferA[i + 6]),
              "m"(vectorBufferA[i + 7]),
              "m"(vectorBufferA[i + 8]),
              "m"(vectorBufferA[i + 9]),
              "m"(vectorBufferA[i + 10]),
              "m"(vectorBufferA[i + 11]),
              "m"(vectorBufferA[i + 12]),
              "m"(vectorBufferA[i + 13]),
              "m"(vectorBufferA[i + 14]),
              "m"(vectorBufferA[i + 15])
          : "ymm0");
    }
#elif __ARM_NEON
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 8)
    {
      __asm__ __volatile__(
          "ldnp x0, x1, [%0]\n"
          "ldnp x0, x1, [%1]\n"
          "ldnp x0, x1, [%2]\n"
          "ldnp x0, x1, [%3]\n"
          "ldnp x0, x1, [%4]\n"
          "ldnp x0, x1, [%5]\n"
          "ldnp x0, x1, [%6]\n"
          "ldnp x0, x1, [%7]"
          : : "r"(&vectorBufferA[i]),
              "r"(&vectorBufferA[i + 1]),
              "r"(&vectorBufferA[i + 2]),
              "r"(&vectorBufferA[i + 3]),
              "r"(&vectorBufferA[i + 4]),
              "r"(&vectorBufferA[i + 5]),
              "r"(&vectorBufferA[i + 6]),
              "r"(&vectorBufferA[i + 7])
          : "x0", "x1");
    }
#else
#error "Unsupported architecture";
#endif
  }
  break;

  case covert_channel::contention_mode::Value::WRITE:
  {
#ifdef __AVX2__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__(
          "vxorps %%ymm0, %%ymm0, %%ymm0\n"
          "vmovntdq %0, %%ymm0\n"
          "vmovntdq %1, %%ymm0\n"
          "vmovntdq %2, %%ymm0\n"
          "vmovntdq %3, %%ymm0\n"
          "vmovntdq %4, %%ymm0\n"
          "vmovntdq %5, %%ymm0\n"
          "vmovntdq %6, %%ymm0\n"
          "vmovntdq %7, %%ymm0\n"
          "vmovntdq %8, %%ymm0\n"
          "vmovntdq %9, %%ymm0\n"
          "vmovntdq %10, %%ymm0\n"
          "vmovntdq %11, %%ymm0\n"
          "vmovntdq %12, %%ymm0\n"
          "vmovntdq %13, %%ymm0\n"
          "vmovntdq %14, %%ymm0\n"
          "vmovntdq %15, %%ymm0"
          : "=m"(vectorBufferB[i]) "=m"(vectorBufferB[i + 1]) "=m"(vectorBufferB[i + 2]) "=m"(vectorBufferB[i + 3]) "=m"(vectorBufferB[i + 4]) "=m"(vectorBufferB[i + 5]) "=m"(vectorBufferB[i + 6]) "=m"(vectorBufferB[i + 7]) "=m"(vectorBufferB[i + 8]) "=m"(vectorBufferB[i + 9]) "=m"(vectorBufferB[i + 10]) "=m"(vectorBufferB[i + 11]) "=m"(vectorBufferB[i + 12]) "=m"(vectorBufferB[i + 13]) "=m"(vectorBufferB[i + 14]) "=m"(vectorBufferB[i + 15])
          : : "ymm0");
    }
#elif __ARM_NEON
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 8)
    {
      __asm__ __volatile__(
          "stnp x0, x1, [%0]\n"
          "stnp x0, x1, [%1]\n"
          "stnp x0, x1, [%2]\n"
          "stnp x0, x1, [%3]\n"
          "stnp x0, x1, [%4]\n"
          "stnp x0, x1, [%5]\n"
          "stnp x0, x1, [%6]\n"
          "stnp x0, x1, [%7]"
          : : "r"(&vectorBufferB[i]),
              "r"(&vectorBufferB[i + 1]),
              "r"(&vectorBufferB[i + 2]),
              "r"(&vectorBufferB[i + 3]),
              "r"(&vectorBufferB[i + 4]),
              "r"(&vectorBufferB[i + 5]),
              "r"(&vectorBufferB[i + 6]),
              "r"(&vectorBufferB[i + 7])
          : "x0", "x1");
    }
#else
#error "Unsupported architecture";
#endif
  }
  break;

  case covert_channel::contention_mode::Value::COPY:
  {
    // // Used to verify the inline assembly works as expected
    // for (std::size_t i = 0; i < this->bufferSize / sizeof(int64_t); i++)
    // {
    //   static_cast<int64_t *>(this->bufferA)[i] = static_cast<int64_t>(i);
    // }

#ifdef __AVX2__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__(
          "vmovntdqa %0, %%ymm0\n"
          "vmovntdqa %1, %%ymm1\n"
          "vmovntdqa %2, %%ymm2\n"
          "vmovntdqa %3, %%ymm3\n"
          "vmovntdqa %4, %%ymm4\n"
          "vmovntdqa %5, %%ymm5\n"
          "vmovntdqa %6, %%ymm6\n"
          "vmovntdqa %7, %%ymm7\n"
          "vmovntdqa %8, %%ymm8\n"
          "vmovntdqa %9, %%ymm9\n"
          "vmovntdqa %10, %%ymm10\n"
          "vmovntdqa %11, %%ymm11\n"
          "vmovntdqa %12, %%ymm12\n"
          "vmovntdqa %13, %%ymm13\n"
          "vmovntdqa %14, %%ymm14\n"
          "vmovntdqa %15, %%ymm15\n"
          "vmovntdq %%ymm0, %0\n"
          "vmovntdq %%ymm1, %0\n"
          "vmovntdq %%ymm2, %0\n"
          "vmovntdq %%ymm3, %0\n"
          "vmovntdq %%ymm4, %0\n"
          "vmovntdq %%ymm5, %0\n"
          "vmovntdq %%ymm6, %0\n"
          "vmovntdq %%ymm7, %0\n"
          "vmovntdq %%ymm8, %0\n"
          "vmovntdq %%ymm9, %0\n"
          "vmovntdq %%ymm10, %0\n"
          "vmovntdq %%ymm11, %0\n"
          "vmovntdq %%ymm12, %0\n"
          "vmovntdq %%ymm13, %0\n"
          "vmovntdq %%ymm14, %0\n"
          "vmovntdq %%ymm15, %0"
          : "=m"(vectorBufferB[i]) "=m"(vectorBufferB[i + 1]) "=m"(vectorBufferB[i + 2]) "=m"(vectorBufferB[i + 3]) "=m"(vectorBufferB[i + 4]) "=m"(vectorBufferB[i + 5]) "=m"(vectorBufferB[i + 6]) "=m"(vectorBufferB[i + 7]) "=m"(vectorBufferB[i + 8]) "=m"(vectorBufferB[i + 9]) "=m"(vectorBufferB[i + 10]) "=m"(vectorBufferB[i + 11]) "=m"(vectorBufferB[i + 12]) "=m"(vectorBufferB[i + 13]) "=m"(vectorBufferB[i + 14]) "=m"(vectorBufferB[i + 15])
          : "m"(vectorBufferA[i]) "m"(vectorBufferA[i + 1]) "m"(vectorBufferA[i + 2]) "m"(vectorBufferA[i + 3]) "m"(vectorBufferA[i + 4]) "m"(vectorBufferA[i + 5]) "m"(vectorBufferA[i + 6]) "m"(vectorBufferA[i + 7]) "m"(vectorBufferA[i + 8]) "m"(vectorBufferA[i + 9]) "m"(vectorBufferA[i + 10]) "m"(vectorBufferA[i + 11]) "m"(vectorBufferA[i + 12]) "m"(vectorBufferA[i + 13]) "m"(vectorBufferA[i + 14]) "m"(vectorBufferA[i + 15])
          : "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7", "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
    }
#elif __ARM_NEON
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 4)
    {
      __asm__ __volatile__(
          "ldnp x0, x1, [%0]\n"
          "ldnp x2, x3, [%1]\n"
          "ldnp x4, x5, [%2]\n"
          "ldnp x6, x7, [%3]\n"
          "stnp x0, x1, [%4]\n"
          "stnp x2, x3, [%5]\n"
          "stnp x4, x5, [%6]\n"
          "stnp x6, x7, [%7]"
          : : "r"(&vectorBufferA[i]),
              "r"(&vectorBufferA[i + 1]),
              "r"(&vectorBufferA[i + 2]),
              "r"(&vectorBufferA[i + 3]),
              "r"(&vectorBufferB[i]),
              "r"(&vectorBufferB[i + 1]),
              "r"(&vectorBufferB[i + 2]),
              "r"(&vectorBufferB[i + 3])
          : "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7");
    }
#else
#error "Unsupported architecture";
#endif

    // // Used to verify the inline assembly works as expected
    // for (std::size_t i = 0; i < this->bufferSize / sizeof(int64_t); i++)
    // {
    //   if (static_cast<int64_t *>(this->bufferA)[i] != static_cast<int64_t *>(this->bufferB)[i])
    //   {
    //     throw std::runtime_error(
    //         "Copy failed at index " + std::to_string(i) + " with value " +
    //         std::to_string(static_cast<int64_t *>(this->bufferA)[i]) + " and " +
    //         std::to_string(static_cast<int64_t *>(this->bufferB)[i]));
    //   }
    // }
  }
  break;

  default:
    throw std::invalid_argument("Invalid/unsupported contention mode");
    break;
  }

  auto end = std::chrono::steady_clock::now();

  // Calculate the bandwidth
  auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
  double bandwidth = static_cast<double>(bufferSize) / static_cast<double>(elapsed);

  if (mode == covert_channel::contention_mode::Value::COPY)
  {
    bandwidth *= 2;
  }

  return bandwidth;
}

covert_channel::contention_generator::~contention_generator()
{
  // Cleanup
  std::free(this->bufferA);
  std::free(this->bufferB);
}
