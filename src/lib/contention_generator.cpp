/**
 * @file Contention generator definition
 */

#include <chrono>
#include <immintrin.h>
#include <iostream>
#include <new>
#include <stdexcept>
#include <stdlib.h>

#include "contention_generator.hpp"

covert_channel::contention_generator::contention_generator(std::size_t _bufferSize)
{
  // Validate parameters
  if (_bufferSize < alignment || _bufferSize % alignment != 0)
  {
    throw std::invalid_argument("Buffer size must be a positive integer multiple of the alignment");
  }

  // Update state
  this->bufferSize = _bufferSize;

  // Allocate the buffer
  buffer = std::aligned_alloc(alignment, _bufferSize);
  if (buffer == nullptr)
  {
    throw std::bad_alloc();
  }
}

double covert_channel::contention_generator::run(covert_channel::contention_mode mode)
{
  auto start = std::chrono::steady_clock::now();

  // Generate contention
  switch (mode)
  {
  case WRITE:
  {
#ifdef __AVX2__
    const __m256i vector = _mm256_setzero_si256();
    __m256i *vectorBuffer = (__m256i *)this->buffer;

    for (std::size_t i = 0; i < this->bufferSize / this->loopBufferSizeDivider; i += this->stride)
    {
      // Manually unroll the loop (To avoid the overhead of the loop)
      _mm256_stream_si256(&vectorBuffer[i], vector);
      _mm256_stream_si256(&vectorBuffer[i + 1], vector);
      _mm256_stream_si256(&vectorBuffer[i + 2], vector);
      _mm256_stream_si256(&vectorBuffer[i + 3], vector);
      _mm256_stream_si256(&vectorBuffer[i + 4], vector);
      _mm256_stream_si256(&vectorBuffer[i + 5], vector);
      _mm256_stream_si256(&vectorBuffer[i + 6], vector);
      _mm256_stream_si256(&vectorBuffer[i + 7], vector);
      _mm256_stream_si256(&vectorBuffer[i + 8], vector);
      _mm256_stream_si256(&vectorBuffer[i + 9], vector);
      _mm256_stream_si256(&vectorBuffer[i + 10], vector);
      _mm256_stream_si256(&vectorBuffer[i + 11], vector);
      _mm256_stream_si256(&vectorBuffer[i + 12], vector);
      _mm256_stream_si256(&vectorBuffer[i + 13], vector);
      _mm256_stream_si256(&vectorBuffer[i + 14], vector);
      _mm256_stream_si256(&vectorBuffer[i + 15], vector);
    }

    // Blackbox the casted buffer to prevent the compiler from optimizing out the loop
    __asm__ __volatile__("" ::"m"(this->buffer));
#else
    throw std::invalid_argument("Unsupported architecture");
#endif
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

  return bandwidth;
}

covert_channel::contention_generator::~contention_generator()
{
  // Cleanup
  std::free(buffer);
}
