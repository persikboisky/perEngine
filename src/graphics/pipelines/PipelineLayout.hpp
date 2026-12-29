//
// Created by kisly on 29.12.2026.
//

#ifndef TESTENGINE_PIPELINELAYOUT_HPP
#define TESTENGINE_PIPELINELAYOUT_HPP

#include "../../exports/macro.hpp"
#include <memory>
#include <vulkan/vulkan.hpp>

namespace perEngine {
class PipelineRegistry;
class PER_ENGINE_API PipelineLayout_HANDLE {
protected:
  friend class PipelineRegistry;
  friend class PipelineLayout;

public:
  static std::unique_ptr<PipelineLayout_HANDLE> create(
      uint64_t cache,
      PipelineRegistry *pipelineRegistry,
      const vk::PipelineLayoutCreateInfo &createInfo);

  ~PipelineLayout_HANDLE();

private:
  PipelineLayout_HANDLE(
      uint64_t cache,
      PipelineRegistry *pipelineRegistry,
      const vk::PipelineLayoutCreateInfo &createInfo);

  uint64_t cache = 0;
  uint32_t count = 0;
  vk::PipelineLayout pipelineLayout = nullptr;
  PipelineRegistry *pipelineRegistry = nullptr;
};

class PER_ENGINE_API PipelineLayout {
protected:
  friend class PipelineRegistry;

public:
  ~PipelineLayout();

private:
  explicit PipelineLayout(PipelineLayout_HANDLE *handle);

  PipelineLayout_HANDLE *handle = nullptr;
};

} // namespace perEngine

#endif // TESTENGINE_PIPELINELAYOUT_HPP
