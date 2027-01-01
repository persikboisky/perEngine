//
// Created by kisly on 20.11.2026.
//

#include "Engine.hpp"
#define GLFW_INCLUDE_VULKAN
#include <scripts/LuaState.hpp>

#include <GLFW/glfw3.h>
#include <consts.hpp>
#include <debug/Logger.hpp>
#include <format>
#include <sstream>
#include <vulkan/vulkan.hpp>

#include <graphics/pipelines/PipelineRegistry.hpp>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

namespace perEngine {

void Engine::init() {
  if (glfwInit() != GLFW_TRUE) {
    debug::THROW_ERR("Failed init glfw");
  }

  if (isEngineDebugEnabled()) {
    const std::string v = glfwGetVersionString();
    debug::Logger("GLFW inited " + v, debug::LOGGER_TYPE::_DEBUG_).print();
  }
}

void Engine::terminate() { glfwTerminate(); }

void Engine::enableEngineDebug(const bool flag) { _engineDebugEnabled = flag; }

void Engine::enableVulkanValidation(const bool flag) {
  _vulkanValidationEnabled = flag;
}
void Engine::enableAllocatorMemoryDebug(const bool flag) {
  _memoryAllocateDebug = flag;
}

void Engine::enableRayTracing(const bool flag) { _raytracing = flag; }

bool Engine::isEngineDebugEnabled() { return _engineDebugEnabled; }

bool Engine::isVulkanValidationEnabled() { return _vulkanValidationEnabled; }

bool Engine::isAllocatorMemoryDebugEnabled() { return _memoryAllocateDebug; }

bool Engine::isRaytracingEnabled() { return _raytracing; }

std::unique_ptr<Engine> Engine::createInstance() {
  return std::unique_ptr<Engine>(new Engine());
}

Engine::~Engine() {
  device.destroyDescriptorPool(descriptorPool);
  device.destroyCommandPool(g_cmdPool);
  device.destroyFence(fence_gq0);
  device.destroy();
  allocator.destroy();
  instance.destroy();
}

void Engine::pollEvents() { glfwPollEvents(); }

Engine::Engine() {
  initInstance();
  choosePhysicalDevice();
  chooseQueueFamilies();
  initDevice();
  initQueues();
  createFences();
  initVMA();
  createCmdPool();
  createDescriptorPool();
  createPipelineRegistry();
}

void Engine::initInstance() {
  constexpr vk::ApplicationInfo applicationInfo =
      vk::ApplicationInfo()
          .setApiVersion(consts::API_VERSION)
          .setApplicationVersion(VK_VERSION_1_0)
          .setPEngineName(consts::ENGINE_NAME.data())
          .setEngineVersion(VK_MAKE_VERSION(0, 0, 1))
          .setPApplicationName(nullptr);

  const std::vector<const char *> validationLayers = {
      consts::API_VALIDATION_LAYER.data()};

  uint32_t extensionCount = 0;

  const auto instanceCreateInfo =
      vk::InstanceCreateInfo()
          .setFlags(vk::InstanceCreateFlags())
          .setPApplicationInfo(&applicationInfo)
          .setEnabledLayerCount(isVulkanValidationEnabled() ? 1 : 0)
          .setPpEnabledLayerNames(validationLayers.data())
          .setPpEnabledExtensionNames(
              glfwGetRequiredInstanceExtensions((&extensionCount)))
          .setEnabledExtensionCount(extensionCount);

  try {
    instance = vk::createInstance(instanceCreateInfo);
  } catch (const std::system_error &e) {
    std::stringstream ss;
    ss << "create Vulkan Instance: " << e.what() << std::endl;
    debug::THROW_ERR(ss);
  }

  if (isEngineDebugEnabled()) {
    debug::PRINT_D("created vulkan instance");
  }
}

void Engine::choosePhysicalDevice() {
  auto errPhysicalDevices = []() -> void {
    debug::THROW_ERR("Your PS don't have GPUs for vulkan API");
  };

  try {
    const std::vector physicalDevices = instance.enumeratePhysicalDevices();

    struct GPUScore {
      uint32_t score{};
      std::string deviceName;
      vk::PhysicalDeviceType deviceType;
      uint32_t apiVersion{};
      uint32_t driverVersion{};
      vk::DeviceSize dedicatedVideoMemory{};

      VkBool32 logicOp = VK_FALSE;
      VkBool32 dynamicRendering = VK_FALSE;
      VkBool32 synchronization2 = VK_FALSE;
      VkBool32 pipelineCreationCacheControl = VK_FALSE;
      VkBool32 bufferDeviceAddress = VK_FALSE;
      VkBool32 shaderInt64 = VK_FALSE;

      bool sampleRateShading = true;
    };

    auto evaluateGPU = [](vk::PhysicalDevice physicalDevice) -> GPUScore {
      GPUScore result = {};
      uint32_t score = 0;

      vk::PhysicalDeviceProperties deviceProperties =
          physicalDevice.getProperties();

      result.deviceName = deviceProperties.deviceName.data();
      result.deviceType = deviceProperties.deviceType;
      result.apiVersion = deviceProperties.apiVersion;
      result.driverVersion = deviceProperties.driverVersion;

      vk::PhysicalDeviceMemoryProperties memoryProperties =
          physicalDevice.getMemoryProperties();

      result.dedicatedVideoMemory = 0;
      for (uint32_t i = 0; i < memoryProperties.memoryHeapCount; i++) {
        if (memoryProperties.memoryHeaps[i].flags &
            vk::MemoryHeapFlagBits::eDeviceLocal) {
          result.dedicatedVideoMemory += memoryProperties.memoryHeaps[i].size;
        }
      }

      switch (deviceProperties.deviceType) {
      case vk::PhysicalDeviceType::eDiscreteGpu:
        score += 10000;
        break;
      case vk::PhysicalDeviceType::eIntegratedGpu:
        score += 5000;
        break;
      case vk::PhysicalDeviceType::eVirtualGpu:
        score += 2000;
        break;
      case vk::PhysicalDeviceType::eCpu:
        score += 500;
        break;
      default:
        score += 1000;
      }

      score += static_cast<uint32_t>(
                   result.dedicatedVideoMemory / (1024 * 1024 * 1024)) *
               1000;

      uint32_t majorVersion = VK_API_VERSION_MAJOR(deviceProperties.apiVersion);
      uint32_t minorVersion = VK_API_VERSION_MINOR(deviceProperties.apiVersion);

      score += majorVersion * 1000 + minorVersion * 100;

      vk::PhysicalDeviceFeatures deviceFeatures = physicalDevice.getFeatures();

      if (deviceFeatures.tessellationShader)
        score += 500;
      if (deviceFeatures.geometryShader)
        score += 500;
      if (deviceFeatures.multiViewport)
        score += 300;
      if (deviceFeatures.textureCompressionBC)
        score += 400;
      if (deviceFeatures.textureCompressionASTC_LDR)
        score += 400;
      if (deviceFeatures.textureCompressionETC2)
        score += 400;
      if (deviceFeatures.dualSrcBlend)
        score += 200;
      if (deviceFeatures.logicOp)
        score += 200;
      if (deviceFeatures.multiDrawIndirect)
        score += 300;
      if (deviceFeatures.drawIndirectFirstInstance)
        score += 300;
      if (deviceFeatures.depthClamp)
        score += 200;
      if (deviceFeatures.depthBiasClamp)
        score += 200;
      if (deviceFeatures.fillModeNonSolid)
        score += 300;
      if (deviceFeatures.wideLines)
        score += 200;
      if (deviceFeatures.largePoints)
        score += 200;
      if (deviceFeatures.occlusionQueryPrecise)
        score += 200;
      if (deviceFeatures.pipelineStatisticsQuery)
        score += 200;

      std::vector<vk::QueueFamilyProperties> queueFamilies =
          physicalDevice.getQueueFamilyProperties();

      for (const auto &queueFamily : queueFamilies) {
        if (queueFamily.queueFlags & vk::QueueFlagBits::eGraphics) {
          score += queueFamily.queueCount * 100;
        }
        if (queueFamily.queueFlags & vk::QueueFlagBits::eCompute) {
          score += queueFamily.queueCount * 150;
        }
        if (queueFamily.queueFlags & vk::QueueFlagBits::eTransfer) {
          score += queueFamily.queueCount * 50;
        }
      }

      vk::PhysicalDeviceVulkan12Features deviceFeatures_v12 = {};
      deviceFeatures_v12.sType =
          vk::StructureType::ePhysicalDeviceVulkan12Features;

      vk::PhysicalDeviceVulkan13Features deviceFeatures_v13 = {};
      deviceFeatures_v13.sType =
          vk::StructureType::ePhysicalDeviceVulkan13Features;
      deviceFeatures_v13.pNext = &deviceFeatures_v12;

      auto physicalDeviceFeatures2 =
          vk::PhysicalDeviceFeatures2().setPNext(&deviceFeatures_v13);
      physicalDevice.getFeatures2(&physicalDeviceFeatures2);

      result.logicOp = deviceFeatures.logicOp;
      result.dynamicRendering = deviceFeatures_v13.dynamicRendering;
      result.synchronization2 = deviceFeatures_v13.synchronization2;
      result.pipelineCreationCacheControl =
          deviceFeatures_v13.pipelineCreationCacheControl;
      result.bufferDeviceAddress = deviceFeatures_v12.bufferDeviceAddress;

      result.sampleRateShading =
          physicalDeviceFeatures2.features.sampleRateShading;
      result.shaderInt64 = physicalDeviceFeatures2.features.shaderInt64;

      result.score = score;
      return result;
    };

    if (Engine::isEngineDebugEnabled()) {
      std::stringstream ss;
      ss << "Your PC has {" << static_cast<uint32_t>(physicalDevices.size())
         << "} GPUs.";
      debug::PRINT_D(ss);

      uint32_t deviceIndex = 0;
      for (const auto &physicalDevice : physicalDevices) {
        VkPhysicalDeviceProperties deviceProperties =
            physicalDevice.getProperties();
        debug::PRINT_D(
            std::format("[id: {}] name: ", deviceIndex) +
            deviceProperties.deviceName);
        deviceIndex++;
      }
    }

    std::vector<GPUScore> gpuScore(physicalDevices.size());
    uint32_t maxScore = 0;
    int32_t gpuIndex = -1;
    for (int32_t i = 0; i < physicalDevices.size(); i++) {
      gpuScore[i] = evaluateGPU(physicalDevices[i]);
      bool flagContinue = false;
      if (gpuScore[i].logicOp != VK_TRUE) {
        debug::Logger(
            std::string(physicalDevices[i].getProperties().deviceName) +
                " hasn't logicOp features",
            debug::LOGGER_TYPE::_WARNING_)
            .print();
        flagContinue = true;
      }

      if (gpuScore[i].dynamicRendering != VK_TRUE) {
        debug::Logger(
            std::string(physicalDevices[i].getProperties().deviceName) +
                " hasn't dynamic rendering features",
            debug::LOGGER_TYPE::_WARNING_)
            .print();
        flagContinue = true;
      }

      if (gpuScore[i].synchronization2 != VK_TRUE) {
        debug::Logger(
            std::string(physicalDevices[i].getProperties().deviceName) +
                " hasn't synchronization2",
            debug::LOGGER_TYPE::_WARNING_)
            .print();
        flagContinue = true;
      }

      if (gpuScore[i].pipelineCreationCacheControl != VK_TRUE) {
        debug::Logger(
            std::string(physicalDevices[i].getProperties().deviceName) +
                " hasn't pipelineCreationCacheControl",
            debug::LOGGER_TYPE::_WARNING_)
            .print();
        flagContinue = true;
      }

      if (gpuScore[i].bufferDeviceAddress != VK_TRUE) {
        debug::Logger(
            std::string(physicalDevices[i].getProperties().deviceName) +
                " hasn't bufferDeviceAddress",
            debug::LOGGER_TYPE::_WARNING_)
            .print();
        flagContinue = true;
      }

      if (gpuScore[i].shaderInt64 != VK_TRUE) {
        debug::PRINT_WAR(
            std::string(physicalDevices[i].getProperties().deviceName) +
            " hasn't shaderInt64");
        flagContinue = true;
      }

      if (flagContinue)
        continue;

      if (maxScore < gpuScore[i].score) {
        maxScore = gpuScore[i].score;
        gpuIndex = i;
      }
    }

    if (gpuIndex == -1)
      debug::THROW_ERR("GPU(s) hasn't dynamic rendering features");

    physicalDevice = physicalDevices[gpuIndex];
    sampleRateShading = gpuScore[gpuIndex].sampleRateShading;

  } catch (const std::system_error &err) {
    errPhysicalDevices();
  }

  if (isEngineDebugEnabled())
    debug::PRINT_D(
        "The engine selected the GPU, name: " +
        std::string(physicalDevice.getProperties().deviceName));
}

void Engine::chooseQueueFamilies() {
  const std::vector<vk::QueueFamilyProperties> queueFamilies =
      physicalDevice.getQueueFamilyProperties();

  graphicsQueueFamilyIndex = UINT32_MAX;

  uint32_t queueFamilyIndex = 0;
  for (const auto &queueFamily : queueFamilies) {
    if (queueFamily.queueFlags & vk::QueueFlagBits::eGraphics) {
      graphicsQueueFamilyIndex = queueFamilyIndex;
      if (glfwGetPhysicalDevicePresentationSupport(
              instance, physicalDevice, graphicsQueueFamilyIndex) ==
          GLFW_TRUE) {
        break;
      }
    }
    queueFamilyIndex++;
  }

  if (graphicsQueueFamilyIndex == UINT32_MAX)
    debug::THROW_ERR("Your graphics queue family is too small");
}

void Engine::initDevice() {
  float queuePriority = 1.0f;
  auto deviceQueueCreateInfo =
      vk::DeviceQueueCreateInfo()
          .setFlags(vk::DeviceQueueCreateFlags())
          .setQueuePriorities(queuePriority)
          .setQueueFamilyIndex(graphicsQueueFamilyIndex)
          .setQueueCount(1);

  std::vector<const char *> deviceExtensions = {
      VK_KHR_SWAPCHAIN_EXTENSION_NAME};

  if (isRaytracingEnabled()) {
    deviceExtensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
    deviceExtensions.push_back(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME);
  }

  vk::PhysicalDeviceAccelerationStructureFeaturesKHR accelFeatures{};
  accelFeatures.accelerationStructure = vk::True;

  vk::PhysicalDeviceRayTracingPipelineFeaturesKHR rtPipelineFeatures{};
  rtPipelineFeatures.rayTracingPipeline = vk::True;
  rtPipelineFeatures.pNext = &accelFeatures;

  vk::PhysicalDeviceVulkan12Features deviceFeatures12 = {};
  deviceFeatures12.bufferDeviceAddress = VK_TRUE;

  vk::PhysicalDeviceVulkan13Features features13 = {};
  features13.dynamicRendering = VK_TRUE;
  features13.synchronization2 = VK_TRUE;
  features13.pipelineCreationCacheControl = VK_TRUE;
  features13.pNext = &deviceFeatures12;

  vk::PhysicalDeviceFeatures2 deviceFeatures2 = {};
  deviceFeatures2.features.sampleRateShading = VK_TRUE;
  deviceFeatures2.features.logicOp = VK_TRUE;
  deviceFeatures2.features.shaderInt64 = VK_TRUE;
  deviceFeatures2.setPNext(&features13);

  auto deviceCreateInfo = vk::DeviceCreateInfo()
                              .setFlags(vk::DeviceCreateFlags())
                              .setQueueCreateInfoCount(1)
                              .setPQueueCreateInfos(&deviceQueueCreateInfo)
                              .setPEnabledExtensionNames(deviceExtensions)
                              .setPNext(deviceFeatures2);

  try {
    device = physicalDevice.createDevice(deviceCreateInfo);
  } catch (const vk::SystemError &err) {
    std::stringstream ss;
    ss << "create logic device, error: " << err.what();
    debug::THROW_ERR(ss);
  }

  if (isEngineDebugEnabled())
    debug::PRINT_D("created vulkan logical device");
}

void Engine::initQueues() {
  device.getQueue(graphicsQueueFamilyIndex, 0, &graphicsQueue_0);
}

void Engine::initVMA() {
  vma::VulkanFunctions vulkanFunctions = {};
  vulkanFunctions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
  vulkanFunctions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
  vulkanFunctions.vkGetPhysicalDeviceProperties = vkGetPhysicalDeviceProperties;
  vulkanFunctions.vkGetPhysicalDeviceMemoryProperties =
      vkGetPhysicalDeviceMemoryProperties;
  vulkanFunctions.vkAllocateMemory = vkAllocateMemory;
  vulkanFunctions.vkFreeMemory = vkFreeMemory;
  vulkanFunctions.vkMapMemory = vkMapMemory;
  vulkanFunctions.vkUnmapMemory = vkUnmapMemory;
  vulkanFunctions.vkFlushMappedMemoryRanges = vkFlushMappedMemoryRanges;
  vulkanFunctions.vkInvalidateMappedMemoryRanges =
      vkInvalidateMappedMemoryRanges;
  vulkanFunctions.vkBindBufferMemory = vkBindBufferMemory;
  vulkanFunctions.vkBindImageMemory = vkBindImageMemory;
  vulkanFunctions.vkGetBufferMemoryRequirements = vkGetBufferMemoryRequirements;
  vulkanFunctions.vkGetImageMemoryRequirements = vkGetImageMemoryRequirements;
  vulkanFunctions.vkCreateBuffer = vkCreateBuffer;
  vulkanFunctions.vkDestroyBuffer = vkDestroyBuffer;
  vulkanFunctions.vkCreateImage = vkCreateImage;
  vulkanFunctions.vkDestroyImage = vkDestroyImage;
  vulkanFunctions.vkCmdCopyBuffer = vkCmdCopyBuffer;
  vulkanFunctions.vkGetBufferMemoryRequirements2KHR =
      vkGetBufferMemoryRequirements2;
  vulkanFunctions.vkGetImageMemoryRequirements2KHR =
      vkGetImageMemoryRequirements2;
  vulkanFunctions.vkBindBufferMemory2KHR = vkBindBufferMemory2;
  vulkanFunctions.vkBindImageMemory2KHR = vkBindImageMemory2;
  vulkanFunctions.vkGetPhysicalDeviceMemoryProperties2KHR =
      vkGetPhysicalDeviceMemoryProperties2;

  vma::DeviceMemoryCallbacks memCallbacks = {};
  memCallbacks.pfnAllocate = &Engine::vmaAllocateCallback;
  memCallbacks.pfnFree = &Engine::vmaFreeCallback;
  memCallbacks.pUserData = this;

  vma::AllocatorCreateInfo allocatorCreateInfo = {};
  allocatorCreateInfo.instance = instance;             // vk::Instance
  allocatorCreateInfo.physicalDevice = physicalDevice; // vk::PhysicalDevice
  allocatorCreateInfo.device = device;                 // vk::Device
  allocatorCreateInfo.pVulkanFunctions = &vulkanFunctions;
  allocatorCreateInfo.vulkanApiVersion = consts::API_VERSION;
  allocatorCreateInfo.flags =
      vma::AllocatorCreateFlagBits::eBufferDeviceAddress;
  allocatorCreateInfo.pDeviceMemoryCallbacks = &memCallbacks;

  std::stringstream ss;
  try {
    allocator = vma::createAllocator(allocatorCreateInfo);
    return;
  } catch (const std::system_error &e) {
    ss << "Error creating allocator: " << e.what()
       << "\nCode: " << e.code().value();
  } catch (const std::exception &e) {
    ss << "Critical error: " << e.what();
  }
  debug::THROW_ERR(ss);
}

void Engine::createFences() {
  auto fenceCreateInfo = vk::FenceCreateInfo();
  fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;

  fence_gq0 = device.createFence(fenceCreateInfo);
}

void Engine::createCmdPool() {
  auto cmdPoolInfo = vk::CommandPoolCreateInfo();
  cmdPoolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
  cmdPoolInfo.queueFamilyIndex = graphicsQueueFamilyIndex;

  g_cmdPool = device.createCommandPool(cmdPoolInfo);
}

void Engine::createDescriptorPool() {
  constexpr uint32_t countSizes = 5;
  vk::DescriptorPoolSize sizes[countSizes] = {};
  sizes[0].type = vk::DescriptorType::eUniformBuffer;
  sizes[0].descriptorCount = consts::MAX_COUNT_UNIFORM_BUFFERS;

  sizes[1].type = vk::DescriptorType::eStorageBuffer;
  sizes[1].descriptorCount = consts::MAX_COUNT_STORAGE_BUFFERS;

  sizes[2].type = vk::DescriptorType::eCombinedImageSampler;
  sizes[2].descriptorCount = consts::MAX_COUNT_COMBINED_IMAGE_SAMPLERS;

  sizes[3].type = vk::DescriptorType::eSampledImage;
  sizes[3].descriptorCount = consts::MAX_COUNT_SAMPLED_IMAGES;

  sizes[4].type = vk::DescriptorType::eSampler;
  sizes[4].descriptorCount = consts::MAX_COUNT_SAMPLERS;

  constexpr auto maxSets =
      consts::MAX_COUNT_UNIFORM_BUFFERS + consts::MAX_COUNT_STORAGE_BUFFERS +
      consts::MAX_COUNT_COMBINED_IMAGE_SAMPLERS +
      consts::MAX_COUNT_SAMPLED_IMAGES + consts::MAX_COUNT_SAMPLERS;

  auto poolCreateInfo = vk::DescriptorPoolCreateInfo();
  poolCreateInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
  poolCreateInfo.maxSets = maxSets;
  poolCreateInfo.poolSizeCount = countSizes;
  poolCreateInfo.pPoolSizes = sizes;

  try {
    descriptorPool = device.createDescriptorPool(poolCreateInfo);
  } catch (...) {
    debug::THROW_ERR("Failed create vulkan descriptor pool");
  }
}

void Engine::createPipelineRegistry() {
  pipelineRegistry =
      std::unique_ptr<PipelineRegistry>(new PipelineRegistry(this));
}

static std::string calcSizeBytes(vk::DeviceSize size) {
  if (size > 1024)
    size /= 1024;
  else
    return std::format("{}bytes", size);

  if (size > 1024)
    size /= 1024;
  else
    return std::format("{}kBytes", size);

  if (size > 1024) {
    size /= 1024;
    return std::format("{}GBytes", size);
  }

  return std::format("{}MBytes", size);
}

void VKAPI_CALL Engine::vmaAllocateCallback(
    const VmaAllocator allocator,
    const uint32_t memoryType,
    VkDeviceMemory memory,
    const VkDeviceSize size,
    void *pUserData) {

  const vk::MemoryPropertyFlags propertyFlags =
      static_cast<vma::Allocator>(allocator)
          .getMemoryProperties()
          ->memoryTypes[memoryType]
          .propertyFlags;

  if ((propertyFlags & vk::MemoryPropertyFlagBits::eDeviceLocal) ==
      vk::MemoryPropertyFlagBits::eDeviceLocal)
    static_cast<Engine *>(pUserData)->VRAM_MemorySize += size;
  else
    static_cast<Engine *>(pUserData)->RAM_MemorySize += size;

  if (isAllocatorMemoryDebugEnabled()) {

    const std::string ss = std::format(
        "ALLOCATE [VRAM:{}, RAM:{}, type:{}] {}",
        calcSizeBytes(static_cast<Engine *>(pUserData)->VRAM_MemorySize),
        calcSizeBytes(static_cast<Engine *>(pUserData)->RAM_MemorySize),
        vk::to_string(propertyFlags), calcSizeBytes(size));

    debug::PRINT_VMA(ss);
  }
}

void VKAPI_CALL Engine::vmaFreeCallback(
    const VmaAllocator allocator,
    const uint32_t memoryType,
    VkDeviceMemory memory,
    const VkDeviceSize size,
    void *pUserData) {
  const vk::MemoryPropertyFlags propertyFlags =
      static_cast<vma::Allocator>(allocator)
          .getMemoryProperties()
          ->memoryTypes[memoryType]
          .propertyFlags;
  if ((propertyFlags & vk::MemoryPropertyFlagBits::eDeviceLocal) ==
      vk::MemoryPropertyFlagBits::eDeviceLocal)
    static_cast<Engine *>(pUserData)->VRAM_MemorySize -= size;
  else
    static_cast<Engine *>(pUserData)->RAM_MemorySize -= size;

  if (isAllocatorMemoryDebugEnabled()) {
    const std::string ss = std::format(
        "FREE [VRAM:{}, RAM:{}, type:{}] {}",
        calcSizeBytes(static_cast<Engine *>(pUserData)->VRAM_MemorySize),
        calcSizeBytes(static_cast<Engine *>(pUserData)->RAM_MemorySize),
        vk::to_string(propertyFlags), calcSizeBytes(size));
    debug::PRINT_VMA_UNDERLINE(ss);
  }
}

} // namespace perEngine
