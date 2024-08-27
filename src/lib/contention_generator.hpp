/**
 * @file Contention generator header
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#ifdef __AVX2__
/**
 * @brief Vector lane size
 */
#define CONTENTION_GENERATOR_LANE_SIZE 32
#elif __ARM_NEON
/**
 * @brief Vector lane size
 */
#define CONTENTION_GENERATOR_LANE_SIZE 16
#else
/**
 * @brief Vector lane size
 */
#define CONTENTION_GENERATOR_LANE_SIZE 16
#endif

/**
 * @brief Covert channel namespace
 */
namespace covert_channel
{
  /**
   * @brief Contention mode class
   */
  class contention_mode
  {
  public:
    /**
     * @brief Contention mode
     */
    enum Value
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
     * @brief Contention mode value constructor
     * @param _value Enum value
     */
    constexpr contention_mode(Value _value) : value(_value) {}

    /**
     * @brief Contention mode string constructor
     * @param mode Contention mode string
     * @throws std::invalid_argument Invalid contention mode
     */
    contention_mode(std::string mode);

    /**
     * @brief Contention mode value operator
     */
    constexpr operator Value() const { return value; }

    /**
     * @brief Contention mode boolean operator (deleted)
     */
    explicit operator bool() const = delete;

    /**
     * @brief Convert a string to a contention mode
     * @param mode Contention mode string
     * @return Contention mode
     */
    const std::string to_string();

  private:
    /**
     * @brief Contention mode
     */
    Value value;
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
    static const std::size_t alignment = 16 * CONTENTION_GENERATOR_LANE_SIZE;

    /**
     * @brief Buffer count
     */
    std::size_t bufferCount;

    /**
     * @brief Buffer size (bytes)
     */
    std::size_t bufferSize;

    /**
     * @brief Read buffers
     */
    std::vector<void *> readBuffers;

    /**
     * @brief Write buffers
     */
    std::vector<void *> writeBuffers;

  public:
    /**
     * @brief Construct a new contention generator object
     * @param bufferCount Buffer count
     * @param bufferSize Buffer size (bytes)
     */
    contention_generator(std::size_t _bufferCount, std::size_t _bufferSize);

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
