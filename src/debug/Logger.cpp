//
// Created by kisly on 20.11.2026.
//

#include "Logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <termcolor/termcolor.hpp>
#include <utility>
#include <vulkan/vulkan.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

static std::string p_vkResultToString(const VkResult result) {
  switch (result) {
  case VK_SUCCESS:
    return "SUCCESS";
  case VK_NOT_READY:
    return "NOT_READY";
  case VK_TIMEOUT:
    return "TIMEOUT";
  case VK_EVENT_SET:
    return "EVENT_SET";
  case VK_EVENT_RESET:
    return "EVENT_RESET";
  case VK_INCOMPLETE:
    return "INCOMPLETE";
  case VK_ERROR_OUT_OF_HOST_MEMORY:
    return "ERROR_OUT_OF_HOST_MEMORY";
  case VK_ERROR_OUT_OF_DEVICE_MEMORY:
    return "ERROR_OUT_OF_DEVICE_MEMORY";
  case VK_ERROR_INITIALIZATION_FAILED:
    return "ERROR_INITIALIZATION_FAILED";
  case VK_ERROR_DEVICE_LOST:
    return "ERROR_DEVICE_LOST";
  case VK_ERROR_EXTENSION_NOT_PRESENT:
    return "ERROR_EXTENSION_NOT_PRESENT";
  case VK_ERROR_LAYER_NOT_PRESENT:
    return "ERROR_LAYER_NOT_PRESENT";
  case VK_ERROR_OUT_OF_DATE_KHR:
    return "ERROR_OUT_OF_DATE_KHR";
  case VK_ERROR_SURFACE_LOST_KHR:
    return "ERROR_SURFACE_LOST_KHR";
  case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR:
    return "ERROR_NATIVE_WINDOW_IN_USE_KHR";
  default:
    return "UNKNOWN_ERROR (" + std::to_string(result) + ")";
  }
}

static void printTime() {
#ifdef _WIN32
  SYSTEMTIME st;
  GetLocalTime(&st);

  std::cout << '[' << st.wYear << '/' << st.wMonth << '/' << st.wDay << ']';
  std::cout << '[' << st.wHour << ':' << st.wMinute << ':' << st.wSecond << '.';
  std::cout << std::setfill('0') << std::setw(3) << st.wMilliseconds << "] -> ";
#else
  auto now = std::chrono::system_clock::now();
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) %
            1000;

  std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
  std::tm *local_tm = std::localtime(&now_time_t);

  std::cout << '[' << (local_tm->tm_year + 1900) << '/'
            << (local_tm->tm_mon + 1) << '/' << local_tm->tm_mday << ']';
  std::cout << '[' << local_tm->tm_hour << ':' << local_tm->tm_min << ':'
            << local_tm->tm_sec << '.';
  std::cout << std::setfill('0') << std::setw(3) << ms.count() << "] -> ";
#endif
}

namespace perEngine::debug {
Logger::Logger(const std::string &str, const LOGGER_TYPE &type)
    : runtime_error(str), type(type) {}

Logger::Logger(const std::stringstream &str, const LOGGER_TYPE &type)
    : runtime_error(str.str()), type(type) {}

std::string Logger::what_str() const { return runtime_error::what(); }

const char *Logger::what() const noexcept { return runtime_error::what(); }

void Logger::print() const {
  printTime();
  switch (type) {
  case LOGGER_TYPE::_ERROR_:
    std::cout << termcolor::red << "[ERROR]: ";
    break;
  case LOGGER_TYPE::_WARNING_:
    std::cout << termcolor::yellow << "[WARNING]: ";
    break;
  case LOGGER_TYPE::_INFO_:
    std::cout << termcolor::green << "[INFO]: ";
    break;
  case LOGGER_TYPE::_DEBUG_:
    std::cout << termcolor::blue << "[DEBUG]: ";
    break;
  case LOGGER_TYPE::_VMA_:
    std::cout << termcolor::magenta << "[VMA]: ";
    break;
  case LOGGER_TYPE::_VMA_UNDERLINE_:
    std::cout << termcolor::yellow << termcolor::underline << "[VMA]: ";
    break;
  case LOGGER_TYPE::_MESSAGE_:
  default:
    std::cout << termcolor::white << "[MESSAGE]: ";
    break;
  }
  std::cout << runtime_error::what() << termcolor::reset << std::endl;
}

void Logger::vulkanCheck(const VkResult result) {
  if (result != VK_SUCCESS)
    throw Logger(p_vkResultToString(result), LOGGER_TYPE::_ERROR_);
}
} // namespace perEngine::debug
