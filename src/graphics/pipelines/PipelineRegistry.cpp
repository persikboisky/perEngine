//
// Created by kisly on 26.12.2026.
//

#include "PipelineRegistry.hpp"
#include "DescriptorSetLayout.hpp"
#include "PipelineLayout.hpp"
#include "engine/Engine.hpp"
#include <algorithm>
#include <cache/cache.hpp>
#include <consts.hpp>
#include <debug/Logger.hpp>

namespace perEngine {
std::unique_ptr<PipelineRegistry> PipelineRegistry::create(
    const std::unique_ptr<Engine> &engine) {
  return std::unique_ptr<PipelineRegistry>(new PipelineRegistry(engine.get()));
}

PipelineRegistry::~PipelineRegistry() {}

std::unique_ptr<DescriptorSetLayout> PipelineRegistry::
    acquireDescriptorSetLayout(
        const vk::DescriptorSetLayoutCreateInfo &createInfo) {

  const uint64_t cache = cache::hash_dset_layout(createInfo);
  if (!dst_layouts.contains(cache)) {
    auto handle = DescriptorSetLayout_HANDLE::create(cache, this, createInfo);
    auto dst = std::unique_ptr<DescriptorSetLayout>(
        new DescriptorSetLayout(handle.get()));

    handle->count++;
    dst_layouts[cache] = std::move(handle);
    return std::move(dst);
  }

  const auto ptr_handle = dst_layouts[cache].get();
  ptr_handle->count++;
  return std::unique_ptr<DescriptorSetLayout>(
      new DescriptorSetLayout(ptr_handle));
}

std::unique_ptr<PipelineLayout> PipelineRegistry::acquirePipelineLayout(
    const vk::PipelineLayoutCreateInfo &createInfo) {

  const auto cache = cache::hash_pipeline_layout(createInfo);
  if (!dst_layouts.contains(cache)) {
    auto handle = PipelineLayout_HANDLE::create(cache, this, createInfo);
    auto pipelineLayout =
        std::unique_ptr<PipelineLayout>(new PipelineLayout(handle.get()));

    handle->count++;
    layouts[cache] = std::move(handle);
    return std::move(pipelineLayout);
  }

  const auto ptr_handle = layouts[cache].get();
  ptr_handle->count++;
  return std::unique_ptr<PipelineLayout>(new PipelineLayout(ptr_handle));
}

PipelineRegistry::PipelineRegistry(const Engine *engine) : engine(engine) {}

void PipelineRegistry::releaseDescriptorSetLayout(const uint64_t cache) {
  const auto ptr = dst_layouts[cache].get();
  ptr->count--;

  if (ptr->count == 0) {
    dst_layouts.erase(cache);
  }
}

void PipelineRegistry::releasePipelineLayout(const uint64_t cache) {
  const auto ptr = layouts[cache].get();
  ptr->count--;

  if (ptr->count == 0) {
    layouts.erase(cache);
  }
}

} // namespace perEngine
