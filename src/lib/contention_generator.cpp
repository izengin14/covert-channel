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
          "lea (%[vectorBufferA]), %%rsi\n" // Load the address of vectorBufferA to source index (rsi)
          "vmovntdqa (%%rsi), %%ymm0\n"
          "vmovntdqa 32(%%rsi), %%ymm1\n"
          "vmovntdqa 64(%%rsi), %%ymm2\n"
          "vmovntdqa 96(%%rsi), %%ymm3\n"
          "vmovntdqa 128(%%rsi), %%ymm4\n"
          "vmovntdqa 160(%%rsi), %%ymm5\n"
          "vmovntdqa 192(%%rsi), %%ymm6\n"
          "vmovntdqa 224(%%rsi), %%ymm7\n"
          "vmovntdqa 256(%%rsi), %%ymm8\n"
          "vmovntdqa 288(%%rsi), %%ymm9\n"
          "vmovntdqa 320(%%rsi), %%ymm10\n"
          "vmovntdqa 352(%%rsi), %%ymm11\n"
          "vmovntdqa 384(%%rsi), %%ymm12\n"
          "vmovntdqa 416(%%rsi), %%ymm13\n"
          "vmovntdqa 448(%%rsi), %%ymm14\n"
          "vmovntdqa 480(%%rsi), %%ymm15\n"
          : : [vectorBufferA] "r"(&vectorBufferA[i])
          : "rsi", "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7", "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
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
          "lea (%[vectorBufferB]), %%rdi\n" // Load the address of vectorBufferB to destination index (rdi)
          "vxorps %%ymm0, %%ymm0, %%ymm0\n" // Zero out the ymm0 register (XOR it with itself)
          "vmovntdq %%ymm0, (%%rdi)\n"
          "vmovntdq %%ymm1, 32(%%rdi)\n"
          "vmovntdq %%ymm2, 64(%%rdi)\n"
          "vmovntdq %%ymm3, 96(%%rdi)\n"
          "vmovntdq %%ymm4, 128(%%rdi)\n"
          "vmovntdq %%ymm5, 160(%%rdi)\n"
          "vmovntdq %%ymm6, 192(%%rdi)\n"
          "vmovntdq %%ymm7, 224(%%rdi)\n"
          "vmovntdq %%ymm8, 256(%%rdi)\n"
          "vmovntdq %%ymm9, 288(%%rdi)\n"
          "vmovntdq %%ymm10, 320(%%rdi)\n"
          "vmovntdq %%ymm11, 352(%%rdi)\n"
          "vmovntdq %%ymm12, 384(%%rdi)\n"
          "vmovntdq %%ymm13, 416(%%rdi)\n"
          "vmovntdq %%ymm14, 448(%%rdi)\n"
          "vmovntdq %%ymm15, 480(%%rdi)\n"
          : : [vectorBufferB] "r"(&vectorBufferB[i])
          : "rdi", "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7", "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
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
          "lea (%[vectorBufferA]), %%rsi\n" // Load the address of vectorBufferA to source index (rsi)
          "lea (%[vectorBufferB]), %%rdi\n" // Load the address of vectorBufferB to destination index (rdi)
          "vmovntdqa (%%rsi), %%ymm0\n"
          "vmovntdqa 32(%%rsi), %%ymm1\n"
          "vmovntdqa 64(%%rsi), %%ymm2\n"
          "vmovntdqa 96(%%rsi), %%ymm3\n"
          "vmovntdqa 128(%%rsi), %%ymm4\n"
          "vmovntdqa 160(%%rsi), %%ymm5\n"
          "vmovntdqa 192(%%rsi), %%ymm6\n"
          "vmovntdqa 224(%%rsi), %%ymm7\n"
          "vmovntdqa 256(%%rsi), %%ymm8\n"
          "vmovntdqa 288(%%rsi), %%ymm9\n"
          "vmovntdqa 320(%%rsi), %%ymm10\n"
          "vmovntdqa 352(%%rsi), %%ymm11\n"
          "vmovntdqa 384(%%rsi), %%ymm12\n"
          "vmovntdqa 416(%%rsi), %%ymm13\n"
          "vmovntdqa 448(%%rsi), %%ymm14\n"
          "vmovntdqa 480(%%rsi), %%ymm15\n"
          "vmovntdq %%ymm0, (%%rdi)\n"
          "vmovntdq %%ymm1, 32(%%rdi)\n"
          "vmovntdq %%ymm2, 64(%%rdi)\n"
          "vmovntdq %%ymm3, 96(%%rdi)\n"
          "vmovntdq %%ymm4, 128(%%rdi)\n"
          "vmovntdq %%ymm5, 160(%%rdi)\n"
          "vmovntdq %%ymm6, 192(%%rdi)\n"
          "vmovntdq %%ymm7, 224(%%rdi)\n"
          "vmovntdq %%ymm8, 256(%%rdi)\n"
          "vmovntdq %%ymm9, 288(%%rdi)\n"
          "vmovntdq %%ymm10, 320(%%rdi)\n"
          "vmovntdq %%ymm11, 352(%%rdi)\n"
          "vmovntdq %%ymm12, 384(%%rdi)\n"
          "vmovntdq %%ymm13, 416(%%rdi)\n"
          "vmovntdq %%ymm14, 448(%%rdi)\n"
          "vmovntdq %%ymm15, 480(%%rdi)\n"
          : : [vectorBufferA] "r"(&vectorBufferA[i]), [vectorBufferB] "r"(&vectorBufferB[i])
          : "rsi", "rdi", "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7", "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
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
