//
// Created by kisly on 05.12.2026.
//

#ifndef TESTENGINE_VIMAGE_HPP
#define TESTENGINE_VIMAGE_HPP

#include "../exports/macro.hpp"
#include "graphics/rendering/Renderer_v1.hpp"

#include <memory>
#include <vk_mem_alloc.hpp>
#include <vulkan/vulkan.hpp>

namespace perEngine {
class Engine;
class PER_ENGINE_API VImage {
protected:
  friend class Renderer_v1;
  friend class RendererInterface;

public:
  static std::unique_ptr<VImage> createColorAttachment(
      Engine *engine,
      uint32_t w,
      uint32_t h,
      vk::Format format,
      vk::ImageUsageFlags usage = static_cast<vk::ImageUsageFlagBits>(0));

  static std::unique_ptr<VImage> createDepthAttachment(
      Engine *engine,
      uint32_t w,
      uint32_t h,
      vk::Format format,
      vk::ImageUsageFlags usage = static_cast<vk::ImageUsageFlagBits>(0));

  ~VImage();

private:
  VImage(
      Engine *engine,
      const vk::ImageCreateInfo &createInfo,
      const vma::AllocationCreateInfo &allocInfo);

  Engine *engine = nullptr;
  vma::Allocation allocation = nullptr;
  vk::Image image = nullptr;
};
} // namespace perEngine

#endif // TESTENGINE_VIMAGE_HPP
