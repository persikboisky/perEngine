//
// Created by kisly on 29.12.2026.
//

#include "DescriptorSetLayout.hpp"
#include "PipelineRegistry.hpp"
#include "engine/Engine.hpp"
#include <debug/Logger.hpp>

namespace perEngine {
std::unique_ptr<DescriptorSetLayout_HANDLE> DescriptorSetLayout_HANDLE::create(
    const uint64_t cache,
    PipelineRegistry *pipelineRegistry,
    const vk::DescriptorSetLayoutCreateInfo &createInfo) {
  return std::unique_ptr<DescriptorSetLayout_HANDLE>(
      new DescriptorSetLayout_HANDLE(cache, pipelineRegistry, createInfo));
}

DescriptorSetLayout_HANDLE::~DescriptorSetLayout_HANDLE() {
  pipelineRegistry->engine->device.destroyDescriptorSetLayout(
      descriptorSetLayout);
}

DescriptorSetLayout_HANDLE::DescriptorSetLayout_HANDLE(
    const uint64_t cache,
    PipelineRegistry *pipelineRegistry,
    const vk::DescriptorSetLayoutCreateInfo &createInfo)
    : cache(cache), pipelineRegistry(pipelineRegistry) {
  descriptorSetLayout =
      pipelineRegistry->engine->device.createDescriptorSetLayout(createInfo);
}

DescriptorSetLayout::~DescriptorSetLayout() {
  if (handle != nullptr) {
    handle->pipelineRegistry->releaseDescriptorSetLayout(handle->cache);
  }
}

vk::DescriptorSetLayout DescriptorSetLayout::getDescriptorSetLayout() const {
  if (handle == nullptr)
    debug::THROW_ERR("PipelineRegistry was deleted");
  return handle->descriptorSetLayout;
}

DescriptorSetLayout::DescriptorSetLayout(DescriptorSetLayout_HANDLE *handle)
    : handle(handle) {}

} // namespace perEngine