//
// Created by kisly on 26.12.2026.
//

#ifndef TESTENGINE_PIPELINEPOOL_HPP
#define TESTENGINE_PIPELINEPOOL_HPP

#include "../../exports/macro.hpp"
#include <memory>
#include <unordered_map>
#include <vulkan/vulkan.hpp>

namespace perEngine {

enum class GRAPHICS_PIPELINE_TYPE : uint32_t { RV1_POST_PROCESS = 0 };

class DescriptorSetLayout_HANDLE;
class DescriptorSetLayout;
class GraphicsPipeline;
class PipelineLayout_HANDLE;
class PipelineLayout;
class Engine;
class PER_ENGINE_API PipelineRegistry {
protected:
  friend class DescriptorSetLayout_HANDLE;
  friend class DescriptorSetLayout;
  friend class PipelineLayout_HANDLE;
  friend class PipelineLayout;
  friend class Engine;

public:
  static std::unique_ptr<PipelineRegistry> create(
      const std::unique_ptr<Engine> &engine);

  ~PipelineRegistry();

  PipelineRegistry(const PipelineRegistry&) = delete;
  PipelineRegistry& operator=(const PipelineRegistry&) = delete;

  std::unique_ptr<DescriptorSetLayout> acquireDescriptorSetLayout(
      const vk::DescriptorSetLayoutCreateInfo &createInfo);
  std::unique_ptr<PipelineLayout> acquirePipelineLayout(
      const vk::PipelineLayoutCreateInfo &createInfo);

private:
  explicit PipelineRegistry(const Engine *engine);

  void releaseDescriptorSetLayout(uint64_t cache);
  void releasePipelineLayout(uint64_t cache);

  const Engine *engine = nullptr;

  std::unordered_map<uint64_t, std::unique_ptr<DescriptorSetLayout_HANDLE>>
      dst_layouts;
  std::unordered_map<uint64_t, std::unique_ptr<PipelineLayout_HANDLE>> layouts;
  // std::unordered_map<uint64_t, std::unique_ptr<GraphicsPipeline>>
  //     graphicsPipelines = {};
};

} // namespace perEngine

#endif // TESTENGINE_PIPELINEPOOL_HPP
