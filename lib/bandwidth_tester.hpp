/**
 * @file Bandwidth tester header
 */

#pragma once

#include <cstddef>
#include <immintrin.h>

/**
 * @brief Bandwidth tester namespace
 */
namespace bandwidth_tester
{
  /**
   * @brief Test mode
   */
  enum test_mode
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
   * @brief Bandwidth tester class
   */
  class tester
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
     * @brief Test batch size (elements)
     */
    static const std::size_t batchSize = 16;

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
     * @brief Construct a new tester object
     * @param bufferSize Buffer size (bytes)
     */
    tester(std::size_t bufferSize);

    /**
     * @brief Run the bandwidth test
     * @param mode Test mode
     * @return Bandwidth (GiB/s)
     */
    double run(test_mode mode);

    /**
     * @brief Destroy the tester object
     */
    ~tester();
  };
} // namespace bandwidth_tester