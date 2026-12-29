//
// Created by kisly on 05.08.2026.
//

#ifndef TESTENGINE_LOGGER_HPP
#define TESTENGINE_LOGGER_HPP

#include "../exports/macro.hpp"
#include <exception>
#include <string>
#include <vulkan/vulkan.hpp>

namespace perEngine::debug {
enum class LOGGER_TYPE : uint32_t {
  _DEBUG_,
  _INFO_,
  _WARNING_,
  _ERROR_,
  _MESSAGE_,
  _VMA_,
  _VMA_UNDERLINE_
};

/**
 * @class Logger
 * @brief Exception-based logging utility for engine diagnostics and Vulkan
 * error handling.
 *
 * Inherits from std::runtime_error to allow throwing log events as exceptions
 * while storing severity/category metadata via LOGGER_TYPE.
 */
class PER_ENGINE_API Logger final : public std::runtime_error {
public:
  /**
   * @brief Constructs a Logger object with a standard string message.
   * @param str The log or error message text.
   * @param type The severity level or category of the log entry.
   */
  Logger(const std::string &str, const LOGGER_TYPE &type);

  /**
   * @brief Constructs a Logger object from a stringstream buffer.
   * @param str The stream containing the formatted log message.
   * @param type The severity level or category of the log entry.
   */
  Logger(const std::stringstream &str, const LOGGER_TYPE &type);

  /**
   * @brief Retrieves the stored error message as a std::string.
   * @return A copy of the underlying exception message.
   */
  std::string what_str() const;

  /**
   * @brief Returns a C-style character string describing the error.
   * @return Pointer to a null-terminated string with explanatory information.
   */
  const char *what() const noexcept override;

  // /**
  // * @brief Outputs the formatted log message and its type to the target
  // output (e.g., console or file).
  // */
  void print() const;

  /**
   * @brief Validates a Vulkan API call result and throws a Logger exception if
   * it failed.
   * @param result The VkResult code returned by a Vulkan function.
   * @throws Logger If result is not equal to VK_SUCCESS.
   */
  static void vulkanCheck(VkResult result);

private:
  LOGGER_TYPE type;
};

inline void THROW_ERR(const std::string &str) {
  throw Logger(str, LOGGER_TYPE::_ERROR_);
}

inline void THROW_ERR(const std::stringstream &str) {
  throw Logger(str, LOGGER_TYPE::_ERROR_);
}

inline void PRINT_WAR(const std::string &str) {
  Logger(str, LOGGER_TYPE::_WARNING_).print();
}

inline void PRINT_WAR(const std::stringstream &str) {
  Logger(str, LOGGER_TYPE::_WARNING_).print();
}

inline void PRINT_D(const std::string &str) {
  Logger(str, LOGGER_TYPE::_DEBUG_).print();
}

inline void PRINT_D(const std::stringstream &str) {
  Logger(str, LOGGER_TYPE::_DEBUG_).print();
}

inline void PRINT_VMA(const std::string &str) {
  Logger(str, LOGGER_TYPE::_VMA_).print();
}

inline void PRINT_VMA_UNDERLINE(const std::stringstream &str) {
  Logger(str, LOGGER_TYPE::_VMA_UNDERLINE_).print();
}

inline void PRINT_VMA_UNDERLINE(const std::string &str) {
  Logger(str, LOGGER_TYPE::_VMA_UNDERLINE_).print();
}
} // namespace perEngine::debug

#endif // TESTENGINE_LOGGER_HPP
