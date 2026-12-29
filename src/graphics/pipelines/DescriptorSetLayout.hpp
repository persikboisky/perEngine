//
// Created by kisly on 29.12.2026.
//

#ifndef TESTENGINE_DESCRIPTORSETLAYOUT_HPP
#define TESTENGINE_DESCRIPTORSETLAYOUT_HPP

#include "../../exports/macro.hpp"
#include <memory>
#include <vulkan/vulkan.hpp>

namespace perEngine {

class PipelineRegistry;
class PER_ENGINE_API DescriptorSetLayout_HANDLE {
protected:
  friend class PipelineRegistry;
  friend class DescriptorSetLayout;

public:
  static std::unique_ptr<DescriptorSetLayout_HANDLE> create(
      uint64_t cache,
      PipelineRegistry *pipelineRegistry,
      const vk::DescriptorSetLayoutCreateInfo &createInfo);

  ~DescriptorSetLayout_HANDLE();

private:
  DescriptorSetLayout_HANDLE(
      uint64_t cache,
      PipelineRegistry *pipelineRegistry,
      const vk::DescriptorSetLayoutCreateInfo &createInfo);

  uint64_t cache = 0;
  uint32_t count = 0;
  vk::DescriptorSetLayout descriptorSetLayout = nullptr;
  PipelineRegistry *pipelineRegistry = nullptr;
};

class PER_ENGINE_API DescriptorSetLayout {
protected:
  friend class PipelineRegistry;

public:
  ~DescriptorSetLayout();

  [[nodiscard]] vk::DescriptorSetLayout getDescriptorSetLayout() const;

private:
  explicit DescriptorSetLayout(DescriptorSetLayout_HANDLE *handle);

  DescriptorSetLayout_HANDLE *handle = nullptr;
};

} // namespace perEngine

#endif // TESTENGINE_DESCRIPTORSETLAYOUT_HPP
