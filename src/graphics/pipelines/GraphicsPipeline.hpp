//
// Created by kisly on 26.12.2026.
//

#ifndef TESTENGINE_GRAPHICSPIPELINE_HPP
#define TESTENGINE_GRAPHICSPIPELINE_HPP

#include "../../exports/macro.hpp"
#include <vulkan/vulkan.hpp>
#include <memory>

namespace perEngine {

class PipelineRegistry;
class PipelineLayout;
class PER_ENGINE_API GraphicsPipeline {
public:
private:
  PipelineRegistry* pipelineRegistry = nullptr;

  std::unique_ptr<PipelineLayout> pipelineLayout;
  vk::Pipeline pipeline = nullptr;
};

} // namespace perEngine

#endif // TESTENGINE_GRAPHICSPIPELINE_HPP
