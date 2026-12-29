//
// Created by kisly on 29.12.2026.
//

#include "PipelineLayout.hpp"

#include "../../engine/Engine.hpp"
#include "PipelineRegistry.hpp"

namespace perEngine {
std::unique_ptr<PipelineLayout_HANDLE> PipelineLayout_HANDLE::create(
    const uint64_t cache,
    PipelineRegistry *pipelineRegistry,
    const vk::PipelineLayoutCreateInfo &createInfo) {
  return std::unique_ptr<PipelineLayout_HANDLE>(
      new PipelineLayout_HANDLE(cache, pipelineRegistry, createInfo));
}

PipelineLayout_HANDLE::~PipelineLayout_HANDLE() {
  pipelineRegistry->engine->device.destroyPipelineLayout(pipelineLayout);
}

PipelineLayout_HANDLE::PipelineLayout_HANDLE(
    const uint64_t cache,
    PipelineRegistry *pipelineRegistry,
    const vk::PipelineLayoutCreateInfo &createInfo)
    : cache(cache), pipelineRegistry(pipelineRegistry) {
  pipelineLayout =
      pipelineRegistry->engine->device.createPipelineLayout(createInfo);
}

PipelineLayout::~PipelineLayout() {
  if (handle != nullptr) {
    handle->pipelineRegistry->releasePipelineLayout(handle->cache);
  }
}

PipelineLayout::PipelineLayout(PipelineLayout_HANDLE *handle)
    : handle(handle) {}

} // namespace perEngine