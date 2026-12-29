//
// Created by kisly on 05.12.2026.
//

#ifndef TESTENGINE_VMA_UTILS_HPP
#define TESTENGINE_VMA_UTILS_HPP

#include "../exports/macro.hpp"
#include <vulkan/vulkan.hpp>

namespace perEngine::vma_utils {
void PER_ENGINE_API throw_err(const vk::SystemError &err);
}

#endif // TESTENGINE_VMA_UTILS_HPP
