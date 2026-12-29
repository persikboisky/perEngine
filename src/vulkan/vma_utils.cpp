//
// Created by kisly on 05.12.2026.
//

#include "vma_utils.hpp"
#include <debug/Logger.hpp>

namespace perEngine::vma_utils {
void throw_err(const vk::SystemError &err) {
  if (err.code() == vk::Result::eErrorOutOfDeviceMemory)
    debug::THROW_ERR(
        "[VMA Error] Out of device memory (VRAM) while creating "
        "image!\n");
  else if (err.code() == vk::Result::eErrorOutOfHostMemory)
    debug::THROW_ERR(
        "[VMA Error] Out of host memory (RAM) while creating image!\n");
  else if (
      err.code() == vk::Result::eErrorFeatureNotPresent ||
      err.code() == vk::Result::eErrorFormatNotSupported)
    debug::THROW_ERR(
        "[VMA Error] Unsupported memory requirements or image format!\n");
  else
    debug::THROW_ERR(
        "[VMA Error] Failed to create image: " + std::string(err.what()));
}
} // namespace perEngine::vma_utils
