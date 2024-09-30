/**
 * @file Contention generator implementation
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <locale>
#include <new>
#include <stdexcept>
#include <unordered_map>

#include "contention_generator.hpp"
#include "precise_sleep.hpp"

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

covert_channel::contention_generator::contention_generator(std::size_t _concurrency, std::size_t _bufferSize)
{
  // Validate parameters
  if (_concurrency == 0 || _bufferSize < alignment || _bufferSize % alignment != 0)
  {
    throw std::invalid_argument("Buffer size must be a positive integer multiple of the alignment");
  }

  // Update state
  this->concurrency = _concurrency;
  this->bufferSize = _bufferSize;
  this->readBufferIndex = 0;
  this->writeBufferIndex = 0;

  // Allocate the buffers
  this->readBuffers.reserve(this->concurrency);
  this->writeBuffers.reserve(this->concurrency);

  for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
  {
    // Allocate the read buffer
    std::uint8_t *readBuffer = static_cast<std::uint8_t *>(std::aligned_alloc(alignment, _bufferSize));
    if (readBuffer == nullptr)
    {
      throw std::bad_alloc();
    }

    // Add the read buffer
    this->readBuffers.push_back(readBuffer);

    // Allocate the write buffer
    std::uint8_t *writeBuffer = static_cast<std::uint8_t *>(std::aligned_alloc(alignment, _bufferSize));
    if (writeBuffer == nullptr)
    {
      throw std::bad_alloc();
    }

    // Add the write buffer
    this->writeBuffers.push_back(writeBuffer);
  }
}

double covert_channel::contention_generator::run(covert_channel::contention_mode mode, bool nonTemporal, std::size_t runLength)
{
  // Validate parameters
  if (runLength == 0)
  {
    throw std::invalid_argument("Run length must be a positive integer");
  }
  else if (runLength % alignment != 0)
  {
    throw std::invalid_argument("Run length must be a multiple of the alignment");
  }

  // Get the current time
  auto t0 = std::chrono::steady_clock::now();

  // Generate contention
  switch (mode)
  {
  case covert_channel::contention_mode::Value::READ:
  {
    if (nonTemporal)
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[readBufferStart]), %%r8\n"

            // Load the buffer end addresses
            "lea (%[readBufferEnd]), %%r10\n"

            // Load the initial buffer pointers
            "lea (%[readBufferInitialPointer]), %%rsi\n"

            // Loop
            "1:\n"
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

            // Update the buffer pointers
            "add $512, %%rsi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r10, %%rsi\n"
            "cmovae %%r8, %%rsi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex])
            : "cc", "rcx", "rsi", "r8", "r10",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x20, %[readBufferStart]\n"

            // Load the buffer end addresses
            "mov x22, %[readBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x24, %[readBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "ldnp x0, x1, [x24]\n"
            "ldnp x2, x3, [x24, #16]\n"
            "ldnp x4, x5, [x24, #32]\n"
            "ldnp x6, x7, [x24, #48]\n"
            "ldnp x8, x9, [x24, #64]\n"
            "ldnp x10, x11, [x24, #80]\n"
            "ldnp x12, x13, [x24, #96]\n"
            "ldnp x14, x15, [x24, #112]\n"

            "ldnp x0, x1, [x24, #128]\n"
            "ldnp x2, x3, [x24, #144]\n"
            "ldnp x4, x5, [x24, #160]\n"
            "ldnp x6, x7, [x24, #176]\n"
            "ldnp x8, x9, [x24, #192]\n"
            "ldnp x10, x11, [x24, #208]\n"
            "ldnp x12, x13, [x24, #224]\n"
            "ldnp x14, x15, [x24, #240]\n"

            "ldnp x0, x1, [x24, #256]\n"
            "ldnp x2, x3, [x24, #272]\n"
            "ldnp x4, x5, [x24, #288]\n"
            "ldnp x6, x7, [x24, #304]\n"
            "ldnp x8, x9, [x24, #320]\n"
            "ldnp x10, x11, [x24, #336]\n"
            "ldnp x12, x13, [x24, #352]\n"
            "ldnp x14, x15, [x24, #368]\n"

            "ldnp x0, x1, [x24, #384]\n"
            "ldnp x2, x3, [x24, #400]\n"
            "ldnp x4, x5, [x24, #416]\n"
            "ldnp x6, x7, [x24, #432]\n"
            "ldnp x8, x9, [x24, #448]\n"
            "ldnp x10, x11, [x24, #464]\n"
            "ldnp x12, x13, [x24, #480]\n"
            "ldnp x14, x15, [x24, #496]\n"

            // Update the buffer pointers
            "add x24, x24, #512\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x24, x22\n"
            "csel x24, x20, x24, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex])
            : "cc", "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10",
              "x11", "x12", "x13", "x14", "x15", "x19", "x20", "x22", "x24");
      }
#else
#error "Unsupported architecture";
#endif
    }
    else
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[readBufferStart]), %%r8\n"

            // Load the buffer end addresses
            "lea (%[readBufferEnd]), %%r10\n"

            // Load the initial buffer pointers
            "lea (%[readBufferInitialPointer]), %%rsi\n"

            // Loop
            "1:\n"
            "vmovdqa (%%rsi), %%ymm0\n"
            "vmovdqa 32(%%rsi), %%ymm1\n"
            "vmovdqa 64(%%rsi), %%ymm2\n"
            "vmovdqa 96(%%rsi), %%ymm3\n"
            "vmovdqa 128(%%rsi), %%ymm4\n"
            "vmovdqa 160(%%rsi), %%ymm5\n"
            "vmovdqa 192(%%rsi), %%ymm6\n"
            "vmovdqa 224(%%rsi), %%ymm7\n"
            "vmovdqa 256(%%rsi), %%ymm8\n"
            "vmovdqa 288(%%rsi), %%ymm9\n"
            "vmovdqa 320(%%rsi), %%ymm10\n"
            "vmovdqa 352(%%rsi), %%ymm11\n"
            "vmovdqa 384(%%rsi), %%ymm12\n"
            "vmovdqa 416(%%rsi), %%ymm13\n"
            "vmovdqa 448(%%rsi), %%ymm14\n"
            "vmovdqa 480(%%rsi), %%ymm15\n"

            // Update the buffer pointers
            "add $512, %%rsi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r10, %%rsi\n"
            "cmovae %%r8, %%rsi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex])
            : "cc", "rcx", "rsi", "r8", "r10",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x20, %[readBufferStart]\n"

            // Load the buffer end addresses
            "mov x22, %[readBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x24, %[readBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "ld1 {v0.16b, v1.16b, v2.16b, v3.16b}, [x24], #64\n"
            "ld1 {v4.16b, v5.16b, v6.16b, v7.16b}, [x24], #64\n"
            "ld1 {v8.16b, v9.16b, v10.16b, v11.16b}, [x24], #64\n"
            "ld1 {v12.16b, v13.16b, v14.16b, v15.16b}, [x24], #64\n"
            "ld1 {v16.16b, v17.16b, v18.16b, v19.16b}, [x24], #64\n"
            "ld1 {v20.16b, v21.16b, v22.16b, v23.16b}, [x24], #64\n"
            "ld1 {v24.16b, v25.16b, v26.16b, v27.16b}, [x24], #64\n"
            "ld1 {v28.16b, v29.16b, v30.16b, v31.16b}, [x24], #64\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x24, x22\n"
            "csel x24, x20, x24, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex])
            : "cc", "x19", "x20", "x21", "x22", "x23", "x24", "x25", "v0", "v1", "v2", "v3",
              "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15", "v16", "v17",
              "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30",
              "v31");
      }
#else
#error "Unsupported architecture";
#endif
    }
  }
  break;

  case covert_channel::contention_mode::Value::WRITE:
  {
    if (nonTemporal)
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[writeBufferStart]), %%r9\n"

            // Load the buffer end addresses
            "lea (%[writeBufferEnd]), %%r11\n"

            // Load the initial buffer pointers
            "lea (%[writeBufferInitialPointer]), %%rdi\n"

            // Loop
            "1:\n"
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

            // Update the buffer pointers
            "add $512, %%rdi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r11, %%rdi\n"
            "cmovae %%r9, %%rdi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "rcx", "rdi", "r9", "r11",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x21, %[writeBufferStart]\n"

            // Load the buffer end addresses
            "mov x23, %[writeBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x25, %[writeBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "stnp x0, x1, [x25]\n"
            "stnp x2, x3, [x25, #16]\n"
            "stnp x4, x5, [x25, #32]\n"
            "stnp x6, x7, [x25, #48]\n"
            "stnp x8, x9, [x25, #64]\n"
            "stnp x10, x11, [x25, #80]\n"
            "stnp x12, x13, [x25, #96]\n"
            "stnp x14, x15, [x25, #112]\n"

            "stnp x0, x1, [x25, #128]\n"
            "stnp x2, x3, [x25, #144]\n"
            "stnp x4, x5, [x25, #160]\n"
            "stnp x6, x7, [x25, #176]\n"
            "stnp x8, x9, [x25, #192]\n"
            "stnp x10, x11, [x25, #208]\n"
            "stnp x12, x13, [x25, #224]\n"
            "stnp x14, x15, [x25, #240]\n"

            "stnp x0, x1, [x25, #256]\n"
            "stnp x2, x3, [x25, #272]\n"
            "stnp x4, x5, [x25, #288]\n"
            "stnp x6, x7, [x25, #304]\n"
            "stnp x8, x9, [x25, #320]\n"
            "stnp x10, x11, [x25, #336]\n"
            "stnp x12, x13, [x25, #352]\n"
            "stnp x14, x15, [x25, #368]\n"

            "stnp x0, x1, [x25, #384]\n"
            "stnp x2, x3, [x25, #400]\n"
            "stnp x4, x5, [x25, #416]\n"
            "stnp x6, x7, [x25, #432]\n"
            "stnp x8, x9, [x25, #448]\n"
            "stnp x10, x11, [x25, #464]\n"
            "stnp x12, x13, [x25, #480]\n"
            "stnp x14, x15, [x25, #496]\n"

            // Update the buffer pointers
            "add x25, x25, #512\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x25, x23\n"
            "csel x25, x21, x25, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10",
              "x11", "x12", "x13", "x14", "x15", "x19", "x21", "x23", "x25");
      }
#else
#error "Unsupported architecture";
#endif
    }
    else
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[writeBufferStart]), %%r9\n"

            // Load the buffer end addresses
            "lea (%[writeBufferEnd]), %%r11\n"

            // Load the initial buffer pointers
            "lea (%[writeBufferInitialPointer]), %%rdi\n"

            // Loop
            "1:\n"
            "vmovdqa %%ymm0, (%%rdi)\n"
            "vmovdqa %%ymm1, 32(%%rdi)\n"
            "vmovdqa %%ymm2, 64(%%rdi)\n"
            "vmovdqa %%ymm3, 96(%%rdi)\n"
            "vmovdqa %%ymm4, 128(%%rdi)\n"
            "vmovdqa %%ymm5, 160(%%rdi)\n"
            "vmovdqa %%ymm6, 192(%%rdi)\n"
            "vmovdqa %%ymm7, 224(%%rdi)\n"
            "vmovdqa %%ymm8, 256(%%rdi)\n"
            "vmovdqa %%ymm9, 288(%%rdi)\n"
            "vmovdqa %%ymm10, 320(%%rdi)\n"
            "vmovdqa %%ymm11, 352(%%rdi)\n"
            "vmovdqa %%ymm12, 384(%%rdi)\n"
            "vmovdqa %%ymm13, 416(%%rdi)\n"
            "vmovdqa %%ymm14, 448(%%rdi)\n"
            "vmovdqa %%ymm15, 480(%%rdi)\n"

            // Update the buffer pointers
            "add $512, %%rdi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r11, %%rdi\n"
            "cmovae %%r9, %%rdi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "rcx", "rdi", "r9", "r11",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x21, %[writeBufferStart]\n"

            // Load the buffer end addresses
            "mov x23, %[writeBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x25, %[writeBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "st1 {v0.16b, v1.16b, v2.16b, v3.16b}, [x25], #64\n"
            "st1 {v4.16b, v5.16b, v6.16b, v7.16b}, [x25], #64\n"
            "st1 {v8.16b, v9.16b, v10.16b, v11.16b}, [x25], #64\n"
            "st1 {v12.16b, v13.16b, v14.16b, v15.16b}, [x25], #64\n"
            "st1 {v16.16b, v17.16b, v18.16b, v19.16b}, [x25], #64\n"
            "st1 {v20.16b, v21.16b, v22.16b, v23.16b}, [x25], #64\n"
            "st1 {v24.16b, v25.16b, v26.16b, v27.16b}, [x25], #64\n"
            "st1 {v28.16b, v29.16b, v30.16b, v31.16b}, [x25], #64\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x25, x23\n"
            "csel x25, x21, x25, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "x19", "x20", "x21", "x22", "x23", "x24", "x25", "v0", "v1", "v2", "v3",
              "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15", "v16", "v17",
              "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30",
              "v31");
      }
#else
#error "Unsupported architecture";
#endif
    }
  }
  break;

  case covert_channel::contention_mode::Value::COPY:
  {
    // Used to verify the inline assembly works as expected
#if CONTENTION_GENERATOR_COPY_VERIFY
    for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
    {
      for (std::size_t item = 0; item < runLength / sizeof(std::uint64_t); item++)
      {
        reinterpret_cast<std::uint64_t *>(this->readBuffers[threadIndex])[item] = static_cast<std::uint64_t>(item);
        reinterpret_cast<std::uint64_t *>(this->writeBuffers[threadIndex])[item] = 0;
      }
    }
#endif

    if (nonTemporal)
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[readBufferStart]), %%r8\n"
            "lea (%[writeBufferStart]), %%r9\n"

            // Load the buffer end addresses
            "lea (%[readBufferEnd]), %%r10\n"
            "lea (%[writeBufferEnd]), %%r11\n"

            // Load the initial buffer pointers
            "lea (%[readBufferInitialPointer]), %%rsi\n"
            "lea (%[writeBufferInitialPointer]), %%rdi\n"

            // Loop
            "1:\n"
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

            // Update the buffer pointers
            "add $512, %%rsi\n"
            "add $512, %%rdi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r10, %%rsi\n"
            "cmovae %%r8, %%rsi\n"
            "cmp %%r11, %%rdi\n"
            "cmovae %%r9, %%rdi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "rcx", "rsi", "rdi", "r8", "r9", "r10", "r11",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x20, %[readBufferStart]\n"
            "mov x21, %[writeBufferStart]\n"

            // Load the buffer end addresses
            "mov x22, %[readBufferEnd]\n"
            "mov x23, %[writeBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x24, %[readBufferInitialPointer]\n"
            "mov x25, %[writeBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "ldnp x0, x1, [x24]\n"
            "ldnp x2, x3, [x24, #16]\n"
            "ldnp x4, x5, [x24, #32]\n"
            "ldnp x6, x7, [x24, #48]\n"
            "ldnp x8, x9, [x24, #64]\n"
            "ldnp x10, x11, [x24, #80]\n"
            "ldnp x12, x13, [x24, #96]\n"
            "ldnp x14, x15, [x24, #112]\n"

            "stnp x0, x1, [x25]\n"
            "stnp x2, x3, [x25, #16]\n"
            "stnp x4, x5, [x25, #32]\n"
            "stnp x6, x7, [x25, #48]\n"
            "stnp x8, x9, [x25, #64]\n"
            "stnp x10, x11, [x25, #80]\n"
            "stnp x12, x13, [x25, #96]\n"
            "stnp x14, x15, [x25, #112]\n"

            "ldnp x0, x1, [x24, #128]\n"
            "ldnp x2, x3, [x24, #144]\n"
            "ldnp x4, x5, [x24, #160]\n"
            "ldnp x6, x7, [x24, #176]\n"
            "ldnp x8, x9, [x24, #192]\n"
            "ldnp x10, x11, [x24, #208]\n"
            "ldnp x12, x13, [x24, #224]\n"
            "ldnp x14, x15, [x24, #240]\n"

            "stnp x0, x1, [x25, #128]\n"
            "stnp x2, x3, [x25, #144]\n"
            "stnp x4, x5, [x25, #160]\n"
            "stnp x6, x7, [x25, #176]\n"
            "stnp x8, x9, [x25, #192]\n"
            "stnp x10, x11, [x25, #208]\n"
            "stnp x12, x13, [x25, #224]\n"
            "stnp x14, x15, [x25, #240]\n"

            "ldnp x0, x1, [x24, #256]\n"
            "ldnp x2, x3, [x24, #272]\n"
            "ldnp x4, x5, [x24, #288]\n"
            "ldnp x6, x7, [x24, #304]\n"
            "ldnp x8, x9, [x24, #320]\n"
            "ldnp x10, x11, [x24, #336]\n"
            "ldnp x12, x13, [x24, #352]\n"
            "ldnp x14, x15, [x24, #368]\n"

            "stnp x0, x1, [x25, #256]\n"
            "stnp x2, x3, [x25, #272]\n"
            "stnp x4, x5, [x25, #288]\n"
            "stnp x6, x7, [x25, #304]\n"
            "stnp x8, x9, [x25, #320]\n"
            "stnp x10, x11, [x25, #336]\n"
            "stnp x12, x13, [x25, #352]\n"
            "stnp x14, x15, [x25, #368]\n"

            "ldnp x0, x1, [x24, #384]\n"
            "ldnp x2, x3, [x24, #400]\n"
            "ldnp x4, x5, [x24, #416]\n"
            "ldnp x6, x7, [x24, #432]\n"
            "ldnp x8, x9, [x24, #448]\n"
            "ldnp x10, x11, [x24, #464]\n"
            "ldnp x12, x13, [x24, #480]\n"
            "ldnp x14, x15, [x24, #496]\n"

            "stnp x0, x1, [x25, #384]\n"
            "stnp x2, x3, [x25, #400]\n"
            "stnp x4, x5, [x25, #416]\n"
            "stnp x6, x7, [x25, #432]\n"
            "stnp x8, x9, [x25, #448]\n"
            "stnp x10, x11, [x25, #464]\n"
            "stnp x12, x13, [x25, #480]\n"
            "stnp x14, x15, [x25, #496]\n"

            // Update the buffer pointers
            "add x24, x24, #512\n"
            "add x25, x25, #512\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x24, x22\n"
            "csel x24, x20, x24, ge\n"
            "cmp x25, x23\n"
            "csel x25, x21, x25, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10",
              "x11", "x12", "x13", "x14", "x15", "x19", "x20", "x21", "x22", "x23", "x24", "x25");
      }
#else
#error "Unsupported architecture";
#endif
    }
    else
    {
#if defined(__AVX2__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "lea (%[runLength]), %%rcx\n"

            // Skip the loop if less than 512 bytes
            "cmp $512, %%rcx\n"
            "jl 2f\n"

            // Load the buffer start addresses
            "lea (%[readBufferStart]), %%r8\n"
            "lea (%[writeBufferStart]), %%r9\n"

            // Load the buffer end addresses
            "lea (%[readBufferEnd]), %%r10\n"
            "lea (%[writeBufferEnd]), %%r11\n"

            // Load the initial buffer pointers
            "lea (%[readBufferInitialPointer]), %%rsi\n"
            "lea (%[writeBufferInitialPointer]), %%rdi\n"

            // Loop
            "1:\n"
            "vmovdqa (%%rsi), %%ymm0\n"
            "vmovdqa 32(%%rsi), %%ymm1\n"
            "vmovdqa 64(%%rsi), %%ymm2\n"
            "vmovdqa 96(%%rsi), %%ymm3\n"
            "vmovdqa 128(%%rsi), %%ymm4\n"
            "vmovdqa 160(%%rsi), %%ymm5\n"
            "vmovdqa 192(%%rsi), %%ymm6\n"
            "vmovdqa 224(%%rsi), %%ymm7\n"
            "vmovdqa 256(%%rsi), %%ymm8\n"
            "vmovdqa 288(%%rsi), %%ymm9\n"
            "vmovdqa 320(%%rsi), %%ymm10\n"
            "vmovdqa 352(%%rsi), %%ymm11\n"
            "vmovdqa 384(%%rsi), %%ymm12\n"
            "vmovdqa 416(%%rsi), %%ymm13\n"
            "vmovdqa 448(%%rsi), %%ymm14\n"
            "vmovdqa 480(%%rsi), %%ymm15\n"

            "vmovdqa %%ymm0, (%%rdi)\n"
            "vmovdqa %%ymm1, 32(%%rdi)\n"
            "vmovdqa %%ymm2, 64(%%rdi)\n"
            "vmovdqa %%ymm3, 96(%%rdi)\n"
            "vmovdqa %%ymm4, 128(%%rdi)\n"
            "vmovdqa %%ymm5, 160(%%rdi)\n"
            "vmovdqa %%ymm6, 192(%%rdi)\n"
            "vmovdqa %%ymm7, 224(%%rdi)\n"
            "vmovdqa %%ymm8, 256(%%rdi)\n"
            "vmovdqa %%ymm9, 288(%%rdi)\n"
            "vmovdqa %%ymm10, 320(%%rdi)\n"
            "vmovdqa %%ymm11, 352(%%rdi)\n"
            "vmovdqa %%ymm12, 384(%%rdi)\n"
            "vmovdqa %%ymm13, 416(%%rdi)\n"
            "vmovdqa %%ymm14, 448(%%rdi)\n"
            "vmovdqa %%ymm15, 480(%%rdi)\n"

            // Update the buffer pointers
            "add $512, %%rsi\n"
            "add $512, %%rdi\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp %%r10, %%rsi\n"
            "cmovae %%r8, %%rsi\n"
            "cmp %%r11, %%rdi\n"
            "cmovae %%r9, %%rdi\n"

            // Update the loop iterator
            "sub $512, %%rcx\n"

            // Jump back to the start of the loop
            "cmp $512, %%rcx\n"
            "jge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "sfence\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "rcx", "rsi", "rdi", "r8", "r9", "r10", "r11",
              "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7",
              "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14", "ymm15");
      }
#elif defined(__ARM_NEON) && defined(__aarch64__)
#pragma omp parallel for
      for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
      {
        __asm__ __volatile__(
            // Load the run length as the loop iterator
            "mov x19, %[runLength]\n"

            // Skip the loop if less than 512 bytes
            "cmp x19, #512\n"
            "blt 2f\n"

            // Load the buffer start addresses
            "mov x20, %[readBufferStart]\n"
            "mov x21, %[writeBufferStart]\n"

            // Load the buffer end addresses
            "mov x22, %[readBufferEnd]\n"
            "mov x23, %[writeBufferEnd]\n"

            // Load the initial buffer pointers
            "mov x24, %[readBufferInitialPointer]\n"
            "mov x25, %[writeBufferInitialPointer]\n"

            // Loop
            "1:\n"
            "ld1 {v0.16b, v1.16b, v2.16b, v3.16b}, [x24], #64\n"
            "ld1 {v4.16b, v5.16b, v6.16b, v7.16b}, [x24], #64\n"
            "ld1 {v8.16b, v9.16b, v10.16b, v11.16b}, [x24], #64\n"
            "ld1 {v12.16b, v13.16b, v14.16b, v15.16b}, [x24], #64\n"
            "ld1 {v16.16b, v17.16b, v18.16b, v19.16b}, [x24], #64\n"
            "ld1 {v20.16b, v21.16b, v22.16b, v23.16b}, [x24], #64\n"
            "ld1 {v24.16b, v25.16b, v26.16b, v27.16b}, [x24], #64\n"
            "ld1 {v28.16b, v29.16b, v30.16b, v31.16b}, [x24], #64\n"

            "st1 {v0.16b, v1.16b, v2.16b, v3.16b}, [x25], #64\n"
            "st1 {v4.16b, v5.16b, v6.16b, v7.16b}, [x25], #64\n"
            "st1 {v8.16b, v9.16b, v10.16b, v11.16b}, [x25], #64\n"
            "st1 {v12.16b, v13.16b, v14.16b, v15.16b}, [x25], #64\n"
            "st1 {v16.16b, v17.16b, v18.16b, v19.16b}, [x25], #64\n"
            "st1 {v20.16b, v21.16b, v22.16b, v23.16b}, [x25], #64\n"
            "st1 {v24.16b, v25.16b, v26.16b, v27.16b}, [x25], #64\n"
            "st1 {v28.16b, v29.16b, v30.16b, v31.16b}, [x25], #64\n"

            // Wrap the buffer pointers (if they exceed the end addresses)
            "cmp x24, x22\n"
            "csel x24, x20, x24, ge\n"
            "cmp x25, x23\n"
            "csel x25, x21, x25, ge\n"

            // Update the loop iterator
            "sub x19, x19, #512\n"

            // Jump back to the start of the loop
            "cmp x19, #512\n"
            "bge 1b\n"

            // End of the loop
            "2:\n"

            // Fence
            "dsb sy\n"
            : : [runLength] "r"(runLength),
                [readBufferStart] "r"(this->readBuffers[threadIndex]),
                [writeBufferStart] "r"(this->writeBuffers[threadIndex]),
                [readBufferEnd] "r"(&this->readBuffers[threadIndex][this->bufferSize - 1]),
                [writeBufferEnd] "r"(&this->writeBuffers[threadIndex][this->bufferSize - 1]),
                [readBufferInitialPointer] "r"(&this->readBuffers[threadIndex][this->readBufferIndex]),
                [writeBufferInitialPointer] "r"(&this->writeBuffers[threadIndex][this->writeBufferIndex])
            : "memory", "cc", "x19", "x20", "x21", "x22", "x23", "x24", "x25", "v0", "v1", "v2", "v3",
              "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15", "v16", "v17",
              "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30",
              "v31");
      }
#else
#error "Unsupported architecture";
#endif
    }

    // Used to verify the inline assembly works as expected
#if CONTENTION_GENERATOR_COPY_VERIFY
    for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
    {
      for (std::size_t item = 0; item < runLength / sizeof(std::uint64_t); item++)
      {
        std::uint64_t itemA = reinterpret_cast<std::uint64_t *>(this->readBuffers[threadIndex])[item];
        std::uint64_t itemB = reinterpret_cast<std::uint64_t *>(this->writeBuffers[threadIndex])[item];

        if (itemA != static_cast<std::uint64_t>(item) || itemB != static_cast<std::uint64_t>(item))
        {
          std::cout << "Copy failed at index " << item << " with value " << itemA << " and " << itemB << std::endl;

          throw std::runtime_error(
              "Copy failed at index " + std::to_string(item) + " with value " + std::to_string(itemA) + " and " + std::to_string(itemB));
        }
      }
    }
#endif
  }
  break;

  default:
  {
    throw std::invalid_argument("Invalid/unsupported contention mode");
  }
  break;
  }

  // Get the current time
  auto t1 = std::chrono::steady_clock::now();

  // Calculate the elapsed time
  auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();

  // Calculate the bandwidth
  double bandwidth = static_cast<double>(runLength) / static_cast<double>(elapsed);

  // Update the buffer indexes
  this->readBufferIndex = (this->readBufferIndex + runLength) % this->bufferSize;
  this->writeBufferIndex = (this->writeBufferIndex + runLength) % this->bufferSize;

  return bandwidth;
}

double covert_channel::contention_generator::calculate_aggregate_bandwidth(covert_channel::contention_mode mode, double perThreadBandwidth)
{
  double bandwidth = perThreadBandwidth * static_cast<double>(this->concurrency);

  if (mode == covert_channel::contention_mode::Value::COPY)
  {
    bandwidth *= 2;
  }

  return bandwidth;
}

double covert_channel::contention_generator::run(covert_channel::contention_mode mode, bool nonTemporal)
{
  // Run the contention generator for the total buffer size
  double perThreadBandwidth = this->run(mode, nonTemporal, this->bufferSize);

  // Calculate the aggregate bandwidth
  return this->calculate_aggregate_bandwidth(mode, perThreadBandwidth);
}

std::tuple<double, std::chrono::nanoseconds> covert_channel::contention_generator::run_for(covert_channel::contention_mode mode, bool nonTemporal, std::chrono::nanoseconds duration)
{
  return this->run_until(mode, nonTemporal, std::chrono::steady_clock::now() + duration);
}

std::tuple<double, std::chrono::nanoseconds> covert_channel::contention_generator::run_until(covert_channel::contention_mode mode, bool nonTemporal, std::chrono::time_point<std::chrono::steady_clock> time)
{
  // Get the current time
  auto t0 = std::chrono::steady_clock::now();

  // Calculate the duration
  auto duration = time - t0;

  // Validate parameters
  if (time <= (t0 + std::chrono::nanoseconds(CONTENTION_GENERATOR_MINIMUM_DURATION)))
  {
    throw std::invalid_argument("Time is too soon");
  }

  // Get the initial per-thread bandwidth
  double perThreadBandwidth = this->run(mode, nonTemporal, CONTENTION_GENERATOR_INITIAL_LENGTH);
  int64_t perThreadBandwidthSamples = 1;

  // Calculate the course desired end time
  auto courseEndTime = t0 + duration * (CONTENTION_GENERATOR_COURSE_SUBDIVISOR - CONTENTION_GENERATOR_COURSE_OFFSET) / CONTENTION_GENERATOR_COURSE_SUBDIVISOR;

  // Course run until the course time is reached
  while (std::chrono::steady_clock::now() < courseEndTime)
  {
    // Calculate the run length (in bytes)
    std::size_t length = (std::min(static_cast<std::size_t>(static_cast<double>(duration.count()) * perThreadBandwidth) / CONTENTION_GENERATOR_COURSE_SUBDIVISOR, this->bufferSize) / this->alignment) * this->alignment;
    if (length < this->alignment)
    {
      break;
    }

    // Run for the calculated length
    double newPerThreadBandwidth = this->run(mode, nonTemporal, length);

    // Update the bandwidth average
    perThreadBandwidth = (perThreadBandwidth * static_cast<double>(perThreadBandwidthSamples) + newPerThreadBandwidth) / (static_cast<double>(perThreadBandwidthSamples) + 1.0f);
    perThreadBandwidthSamples++;
  }

  // Get the epsilon (time to get the current time)
  auto t1 = std::chrono::steady_clock::now();
  auto t2 = std::chrono::steady_clock::now();
  auto epsilon = t2 - t1;

  // Calculate the fine desired end time
  auto desiredEndTime = time - epsilon;

  // Fine run until the fine desired time is reached
  while (std::chrono::steady_clock::now() < desiredEndTime)
  {
    // Calculate the run length (in bytes)
    std::size_t length = (std::min(static_cast<std::size_t>((static_cast<double>(CONTENTION_GENERATOR_COURSE_OFFSET) / static_cast<double>(CONTENTION_GENERATOR_COURSE_SUBDIVISOR)) * static_cast<double>(duration.count()) * perThreadBandwidth) / CONTENTION_GENERATOR_FINE_SUBDIVISOR, this->bufferSize) / this->alignment) * this->alignment;
    if (length < this->alignment)
    {
      break;
    }

    // Run for the calculated length
    double newPerThreadBandwidth = this->run(mode, nonTemporal, length);

    // Update the bandwidth average
    perThreadBandwidth = (perThreadBandwidth * static_cast<double>(perThreadBandwidthSamples) + newPerThreadBandwidth) / (static_cast<double>(perThreadBandwidthSamples) + 1.0f);
    perThreadBandwidthSamples++;
  }

  // Get the current time
  auto t3 = std::chrono::steady_clock::now();

  // Calculate the error
  auto error = duration - (t3 - t0);

  // Calculate the aggregate bandwidth
  double aggregateBandwidth = this->calculate_aggregate_bandwidth(mode, perThreadBandwidth);

  return std::make_tuple(aggregateBandwidth, error);
}

covert_channel::contention_generator::~contention_generator()
{
  // Cleanup
  for (std::size_t threadIndex = 0; threadIndex < this->concurrency; threadIndex++)
  {
    std::free(this->readBuffers[threadIndex]);
    std::free(this->writeBuffers[threadIndex]);
  }
}
