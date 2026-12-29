//
// Created by kisly on 05.12.2026.
//

#include "VImage.hpp"
#include "vma_utils.hpp"
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <vulkan/vulkan.hpp>

namespace perEngine {
std::unique_ptr<VImage> VImage::createColorAttachment(
    Engine *engine,
    const uint32_t w,
    const uint32_t h,
    const vk::Format format,
    const vk::ImageUsageFlags usage) {

  auto imageCreateInfo = vk::ImageCreateInfo();
  imageCreateInfo.flags = vk::ImageCreateFlags();
  imageCreateInfo.imageType = vk::ImageType::e2D;
  imageCreateInfo.format = format;
  imageCreateInfo.extent.width = w;
  imageCreateInfo.extent.height = h;
  imageCreateInfo.extent.depth = 1;
  imageCreateInfo.mipLevels = 1;
  imageCreateInfo.arrayLayers = 1;
  imageCreateInfo.samples = vk::SampleCountFlagBits::e1;
  imageCreateInfo.tiling = vk::ImageTiling::eOptimal;
  imageCreateInfo.usage = usage | vk::ImageUsageFlagBits::eColorAttachment;
  imageCreateInfo.sharingMode = vk::SharingMode::eExclusive;
  imageCreateInfo.queueFamilyIndexCount = 0;
  imageCreateInfo.pQueueFamilyIndices = nullptr;
  imageCreateInfo.initialLayout = vk::ImageLayout::eUndefined;

  vma::AllocationCreateInfo allocInfo = {};
  allocInfo.usage = vma::MemoryUsage::eAutoPreferDevice;
  allocInfo.flags = vma::AllocationCreateFlagBits::eDedicatedMemory;

  return std::unique_ptr<VImage>(
      new VImage(engine, imageCreateInfo, allocInfo));
}

std::unique_ptr<VImage> VImage::createDepthAttachment(
    Engine *engine,
    const uint32_t w,
    const uint32_t h,
    const vk::Format format,
    const vk::ImageUsageFlags usage) {
  auto imageCreateInfo = vk::ImageCreateInfo();
  imageCreateInfo.flags = vk::ImageCreateFlags();
  imageCreateInfo.imageType = vk::ImageType::e2D;
  imageCreateInfo.format = format;
  imageCreateInfo.extent.width = w;
  imageCreateInfo.extent.height = h;
  imageCreateInfo.extent.depth = 1;
  imageCreateInfo.mipLevels = 1;
  imageCreateInfo.arrayLayers = 1;
  imageCreateInfo.samples = vk::SampleCountFlagBits::e1;
  imageCreateInfo.tiling = vk::ImageTiling::eOptimal;
  imageCreateInfo.usage =
      usage | vk::ImageUsageFlagBits::eDepthStencilAttachment;
  imageCreateInfo.sharingMode = vk::SharingMode::eExclusive;
  imageCreateInfo.queueFamilyIndexCount = 0;
  imageCreateInfo.pQueueFamilyIndices = nullptr;
  imageCreateInfo.initialLayout = vk::ImageLayout::eUndefined;

  vma::AllocationCreateInfo allocInfo = {};
  allocInfo.usage = vma::MemoryUsage::eAutoPreferDevice;
  allocInfo.flags = vma::AllocationCreateFlagBits::eDedicatedMemory;

  return std::unique_ptr<VImage>(
      new VImage(engine, imageCreateInfo, allocInfo));
}

VImage::~VImage() { engine->allocator.destroyImage(image, allocation); }

VImage::VImage(
    Engine *engine,
    const vk::ImageCreateInfo &createInfo,
    const vma::AllocationCreateInfo &allocInfo)
    : engine(engine) {
  try {
    std::tie(allocation, image) =
        engine->allocator.createImage(createInfo, allocInfo);

  } catch (const vk::SystemError &err) {
    vma_utils::throw_err(err);
  } catch (const std::exception &err) {
    debug::THROW_ERR("[Error] Unexpected exception during image creation: ");
  }
}
} // namespace perEngine
