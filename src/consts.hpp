//
// Created by kisly on 25.12.2026.
//

#ifndef TESTENGINE_DEFINES_HPP
#define TESTENGINE_DEFINES_HPP

#include <string_view>
#include <vulkan/vulkan.hpp>

namespace perEngine::consts {

// settings for vulkan api
inline constexpr std::string_view ENGINE_NAME = "perEngine";
inline constexpr std::string_view APP_NAME = "app_perEngine";
inline constexpr std::string_view API_VALIDATION_LAYER = "VK_LAYER_KHRONOS_validation";
inline constexpr uint32_t API_VERSION = VK_API_VERSION_1_3;

// shader funcs names
inline constexpr std::string_view NAME_MAIN_FUNC_VERT_SHADER = "vertexMain";
inline constexpr std::string_view NAME_MAIN_FUNC_FRAG_SHADER = "fragmentMain";

// spirv compiler version
inline constexpr std::string_view SPIRV_VERSION = "spirv_1_5";

// descriptos pool sizes
inline constexpr uint32_t MAX_COUNT_UNIFORM_BUFFERS = 10;
inline constexpr uint32_t MAX_COUNT_STORAGE_BUFFERS = 10;
inline constexpr uint32_t MAX_COUNT_COMBINED_IMAGE_SAMPLERS = 1;
inline constexpr uint32_t MAX_COUNT_SAMPLED_IMAGES = 100;
inline constexpr uint32_t MAX_COUNT_SAMPLERS = 10;


} // namespace perEngine::consts

#endif // TESTENGINE_DEFINES_HPP
