//
// Created by kisly on 05.08.2026.
//

#ifndef PER_ENGINE_ENGINE_HPP
#define PER_ENGINE_ENGINE_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <vk_mem_alloc.hpp>
#include <vulkan/vulkan.hpp>

namespace perEngine {
class LuaState;
class PipelineRegistry;

/**
 * @class Engine
 * @brief Core engine class responsible for managing the Vulkan lifecycle,
 * hardware device selection, and memory allocation.
 */
class PER_ENGINE_API Engine {
protected:
  friend class Renderer_v1;
  friend class RendererInterface;
  friend class VImage;
  friend class Project;
  friend class PipelineRegistry;
  friend class DescriptorSetLayout_HANDLE;
  friend class PipelineLayout_HANDLE;

public:
  /**
   * @brief Initializes global engine subsystems and underlying graphics
   * dependencies.
   * @note Should be called before creating an Engine instance.
   */
  static void init();

  /**
   * @brief Shuts down global engine subsystems and releases static resources.
   */
  static void terminate();

  /**
   * @brief Enables or disables internal engine debug logging and diagnostics.
   * @param flag True to enable debug mode, false to disable. Defaults to true.
   */
  static void enableEngineDebug(bool flag = true);

  /**
   * @brief Enables or disables Vulkan validation layers for API error checking.
   * @param flag True to enable validation layers, false to disable. Defaults to
   * true.
   * @note Must be configured prior to Engine instance creation.
   */
  static void enableVulkanValidation(bool flag = true);

  /**
   * @brief Enables or disables debug tracking for Vulkan Memory Allocator (VMA)
   * allocations.
   * @param flag True to enable memory allocation callbacks, false to disable.
   * Defaults to true.
   */
  static void enableAllocatorMemoryDebug(bool flag = true);

  /**
   * @brief Enables or disables hardware ray tracing extensions and features.
   * @param flag True to enable ray tracing support, false to disable. Defaults
   * to true.
   * @note Must be configured prior to Engine instance creation.
   */
  static void enableRayTracing(bool flag = true);

  /**
   * @brief Checks whether internal engine debug mode is currently active.
   * @return True if engine debugging is enabled, false otherwise.
   */
  static bool isEngineDebugEnabled();

  /**
   * @brief Checks whether Vulkan validation layers are enabled.
   * @return True if validation layers are active, false otherwise.
   */
  static bool isVulkanValidationEnabled();

  /**
   * @brief Checks whether VMA memory allocation debugging is enabled.
   * @return True if memory allocation tracking is active, false otherwise.
   */
  static bool isAllocatorMemoryDebugEnabled();

  /**
   * @brief Checks whether hardware ray tracing support is enabled.
   * @return True if ray tracing is enabled, false otherwise.
   */
  static bool isRaytracingEnabled();

  /**
   * @brief Creates and initializes a new Engine instance.
   * @return A std::unique_ptr managing the newly created Engine object.
   * @throws Logger If Vulkan initialization, device selection, or VMA setup
   * fails.
   */
  static std::unique_ptr<Engine> createInstance();

  /**
   * @brief Destroys the Engine instance and cleans up Vulkan devices, queues,
   * and allocators.
   */
  ~Engine();

  /**
   * @brief update all events
   */
  static void pollEvents();

private:
  Engine();

  void initInstance();
  void choosePhysicalDevice();
  void chooseQueueFamilies();
  void initDevice();
  void initQueues();
  void initVMA();
  void createFences();
  void createCmdPool();
  void createDescriptorPool();
  void createPipelineRegistry();

  static void vmaAllocateCallback(
      VmaAllocator allocator,
      uint32_t memoryType,
      VkDeviceMemory memory,
      VkDeviceSize size,
      void *pUserData);
  static void vmaFreeCallback(
      VmaAllocator allocator,
      uint32_t memoryType,
      VkDeviceMemory memory,
      VkDeviceSize size,
      void *pUserData);

  vk::Instance instance = VK_NULL_HANDLE;
  vk::PhysicalDevice physicalDevice = VK_NULL_HANDLE;
  vk::Device device = VK_NULL_HANDLE;

  vma::Allocator allocator = VK_NULL_HANDLE;

  uint32_t graphicsQueueFamilyIndex = UINT32_MAX;

  vk::Queue graphicsQueue_0 = VK_NULL_HANDLE;
  vk::Fence fence_gq0 = VK_NULL_HANDLE;

  vk::CommandPool g_cmdPool = VK_NULL_HANDLE;
  vk::CommandBuffer g_utility_cmd = VK_NULL_HANDLE;

  vk::DescriptorPool descriptorPool = VK_NULL_HANDLE;
  std::unique_ptr<PipelineRegistry> pipelineRegistry;

  /// global settings of engine
  inline static bool _engineDebugEnabled = false;
  inline static bool _vulkanValidationEnabled = false;
  inline static bool _memoryAllocateDebug = false;
  inline static bool _raytracing = false;
  // inline static uint32_t COUNT_IMAGES_OF_SWAPCHAIN = 3;
  inline static uint32_t MAX_FRAMES_IN_FLIGHT = 2;

  uint32_t VRAM_MemorySize = 0;
  uint32_t RAM_MemorySize = 0;

  bool sampleRateShading = false;
};
} // namespace perEngine

#endif // PER_ENGINE_ENGINE_HPP
