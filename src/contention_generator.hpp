/**
 * @file Contention generator header
 */

#pragma once

#include <cstddef>
#include <immintrin.h>

/**
 * @brief Covert channel namespace
 */
namespace covert_channel
{
  /**
   * @brief Contention mode
   */
  enum contention_mode
  {
    /**
     * @brief Only read from the buffer
     */
    READ,

    /**
     * @brief Only write to the buffer
     */
    WRITE,

    /**
     * @brief Read from and write to the buffer
     */
    COPY
  };

  /**
   * @brief Contention generator class
   */
  class contention_generator
  {
  private:
    /**
     * @brief Buffer alignment (bytes)
     */
    static const std::size_t alignment =
#ifdef __AVX2__
        sizeof(__m256i)
#else
        16
#endif
        ;

    /**
     * @brief Loop stride (bytes)
     */
    static const std::size_t stride = 16;
      
    /**
     * @brief Loop buffer size divider
    */
    static const std::size_t loopBufferSizeDivider =
#ifdef __AVX2__
        sizeof(__m256i)
#else
        16
#endif
        ;

    /**
     * @brief Buffer size (bytes)
     */
    std::size_t bufferSize;

    /**
     * @brief Buffer
     */
    void *buffer;

  public:
    /**
     * @brief Construct a new contention generator object
     * @param bufferSize Buffer size (bytes)
     */
    contention_generator(std::size_t bufferSize);

    /**
     * @brief Run the contention generator
     * @param mode Contention mode
     * @return Bandwidth (GB/s)
     */
    double run(contention_mode mode);

    /**
     * @brief Destroy the contention generator object
     */
    ~contention_generator();
  };
} // namespace contention_generator