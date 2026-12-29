//
// Created by kisly on 26.12.2026.
//

#ifndef TESTENGINE_GRAPHICSPIPELINE_HPP
#define TESTENGINE_GRAPHICSPIPELINE_HPP

#include "../../exports/macro.hpp"
#include <vulkan/vulkan.hpp>

namespace perEngine {

class PipelineRegistry;
class PER_ENGINE_API GraphicsPipeline {
public:
private:
  PipelineRegistry* pipelinePool = nullptr;

  vk::PipelineLayout pipelineLayout = nullptr;
  vk::Pipeline pipeline = nullptr;
};

} // namespace perEngine

#endif // TESTENGINE_GRAPHICSPIPELINE_HPP
