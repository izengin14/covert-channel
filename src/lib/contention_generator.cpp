/**
 * @file Contention generator definition
 */

#include <chrono>
#include <iostream>
#include <locale>
#include <new>
#include <stdexcept>
#include <stdlib.h>

#ifdef __AVX2__
#include <immintrin.h>
#endif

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
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 1]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 2]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 3]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 4]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 5]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 6]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 7]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 8]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 9]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 10]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 11]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 12]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 13]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 14]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i + 15]) : "ymm0");
    }
#elif __ARM_NEON__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 1]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 2]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 3]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 4]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 5]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 6]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 7]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 8]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 9]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 10]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 11]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 12]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 13]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 14]) : "x0", "x1");
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i + 15]) : "x0", "x1");
    }
#else
#error "Unsupported architecture";
#endif
  }
  break;

  case covert_channel::contention_mode::Value::WRITE:
  {
#ifdef __AVX2__
    const __m256i vector = _mm256_setzero_si256();

    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 1]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 2]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 3]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 4]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 5]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 6]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 7]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 8]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 9]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 10]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 11]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 12]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 13]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 14]) : "x"(vector) : "memory");
      __asm__ __volatile__("vmovntdq %1, %0" : "=m"(vectorBufferB[i + 15]) : "x"(vector) : "memory");
    }
#elif __ARM_NEON__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 1]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 2]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 3]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 4]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 5]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 6]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 7]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 8]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 9]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 10]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 11]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 12]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 13]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 14]) : "x0", "x1");
      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i + 15]) : "x0", "x1");
    }
#else
#error "Unsupported architecture";
#endif
  }
  break;

  case covert_channel::contention_mode::Value::COPY:
  {
    // for (std::size_t i = 0; i < this->bufferSize / sizeof(int64_t); i++)
    // {
    //   static_cast<int64_t *>(this->bufferA)[i] = static_cast<int64_t>(i);
    // }

#ifdef __AVX2__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 16)
    {
      __asm__ __volatile__("vmovntdqa %0, %%ymm0" : : "m"(vectorBufferA[i]) : "ymm0");
      __asm__ __volatile__("vmovntdqa %0, %%ymm1" : : "m"(vectorBufferA[i + 1]) : "ymm1");
      __asm__ __volatile__("vmovntdqa %0, %%ymm2" : : "m"(vectorBufferA[i + 2]) : "ymm2");
      __asm__ __volatile__("vmovntdqa %0, %%ymm3" : : "m"(vectorBufferA[i + 3]) : "ymm3");
      __asm__ __volatile__("vmovntdqa %0, %%ymm4" : : "m"(vectorBufferA[i + 4]) : "ymm4");
      __asm__ __volatile__("vmovntdqa %0, %%ymm5" : : "m"(vectorBufferA[i + 5]) : "ymm5");
      __asm__ __volatile__("vmovntdqa %0, %%ymm6" : : "m"(vectorBufferA[i + 6]) : "ymm6");
      __asm__ __volatile__("vmovntdqa %0, %%ymm7" : : "m"(vectorBufferA[i + 7]) : "ymm7");
      __asm__ __volatile__("vmovntdqa %0, %%ymm8" : : "m"(vectorBufferA[i + 8]) : "ymm8");
      __asm__ __volatile__("vmovntdqa %0, %%ymm9" : : "m"(vectorBufferA[i + 9]) : "ymm9");
      __asm__ __volatile__("vmovntdqa %0, %%ymm10" : : "m"(vectorBufferA[i + 10]) : "ymm10");
      __asm__ __volatile__("vmovntdqa %0, %%ymm11" : : "m"(vectorBufferA[i + 11]) : "ymm11");
      __asm__ __volatile__("vmovntdqa %0, %%ymm12" : : "m"(vectorBufferA[i + 12]) : "ymm12");
      __asm__ __volatile__("vmovntdqa %0, %%ymm13" : : "m"(vectorBufferA[i + 13]) : "ymm13");
      __asm__ __volatile__("vmovntdqa %0, %%ymm14" : : "m"(vectorBufferA[i + 14]) : "ymm14");
      __asm__ __volatile__("vmovntdqa %0, %%ymm15" : : "m"(vectorBufferA[i + 15]) : "ymm15");

      __asm__ __volatile__("vmovntdq %%ymm0, %0" : "=m"(vectorBufferB[i]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm1, %0" : "=m"(vectorBufferB[i + 1]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm2, %0" : "=m"(vectorBufferB[i + 2]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm3, %0" : "=m"(vectorBufferB[i + 3]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm4, %0" : "=m"(vectorBufferB[i + 4]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm5, %0" : "=m"(vectorBufferB[i + 5]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm6, %0" : "=m"(vectorBufferB[i + 6]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm7, %0" : "=m"(vectorBufferB[i + 7]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm8, %0" : "=m"(vectorBufferB[i + 8]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm9, %0" : "=m"(vectorBufferB[i + 9]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm10, %0" : "=m"(vectorBufferB[i + 10]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm11, %0" : "=m"(vectorBufferB[i + 11]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm12, %0" : "=m"(vectorBufferB[i + 12]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm13, %0" : "=m"(vectorBufferB[i + 13]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm14, %0" : "=m"(vectorBufferB[i + 14]) : : "memory");
      __asm__ __volatile__("vmovntdq %%ymm15, %0" : "=m"(vectorBufferB[i + 15]) : : "memory");
    }
#elif __ARM_NEON__
    for (std::size_t i = 0; i < this->bufferSize / sizeof(vector_element_s); i += 8)
    {
      __asm__ __volatile__("ldnp x0, x1, [%0]" : : "r"(vectorBufferA[i]) : "x0", "x1");
      __asm__ __volatile__("ldnp x2, x3, [%0]" : : "r"(vectorBufferA[i + 1]) : "x2", "x3");
      __asm__ __volatile__("ldnp x4, x5, [%0]" : : "r"(vectorBufferA[i + 2]) : "x4", "x5");
      __asm__ __volatile__("ldnp x6, x7, [%0]" : : "r"(vectorBufferA[i + 3]) : "x6", "x7");
      __asm__ __volatile__("ldnp x8, x9, [%0]" : : "r"(vectorBufferA[i + 4]) : "x8", "x9");
      __asm__ __volatile__("ldnp x10, x11, [%0]" : : "r"(vectorBufferA[i + 5]) : "x10", "x11");
      __asm__ __volatile__("ldnp x12, x13, [%0]" : : "r"(vectorBufferA[i + 6]) : "x12", "x13");
      __asm__ __volatile__("ldnp x14, x15, [%0]" : : "r"(vectorBufferA[i + 7]) : "x14", "x15");

      __asm__ __volatile__("stnp x0, x1, [%0]" : : "r"(vectorBufferB[i]) : "x0", "x1");
      __asm__ __volatile__("stnp x2, x3, [%0]" : : "r"(vectorBufferB[i + 1]) : "x2", "x3");
      __asm__ __volatile__("stnp x4, x5, [%0]" : : "r"(vectorBufferB[i + 2]) : "x4", "x5");
      __asm__ __volatile__("stnp x6, x7, [%0]" : : "r"(vectorBufferB[i + 3]) : "x6", "x7");
      __asm__ __volatile__("stnp x8, x9, [%0]" : : "r"(vectorBufferB[i + 4]) : "x8", "x9");
      __asm__ __volatile__("stnp x10, x11, [%0]" : : "r"(vectorBufferB[i + 5]) : "x10", "x11");
      __asm__ __volatile__("stnp x12, x13, [%0]" : : "r"(vectorBufferB[i + 6]) : "x12", "x13");
      __asm__ __volatile__("stnp x14, x15, [%0]" : : "r"(vectorBufferB[i + 7]) : "x14", "x15");
    }
#else
#error "Unsupported architecture";
#endif

    // for (std::size_t i = 0; i < this->bufferSize / sizeof(int64_t); i++)
    // {
    //   if (static_cast<int64_t *>(this->bufferA)[i] != static_cast<int64_t *>(this->bufferB)[i])
    //   {
    //     throw std::runtime_error("Copy failed at index " + std::to_string(i));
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
