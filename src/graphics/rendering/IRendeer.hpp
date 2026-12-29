//
// Created by kisly on 03.12.2026.
//

#ifndef TESTENGINE_IRENDEER_HPP
#define TESTENGINE_IRENDEER_HPP

#include <vulkan/vulkan.hpp>

namespace perEngine {
class IRenderer {
public:
  virtual ~IRenderer() = default;

protected:
  virtual void recordCmd(
      const vk::CommandBuffer &cmd, uint32_t index, vk::Rect2D area) = 0;
  virtual void createRenderResource(
      uint32_t width, uint32_t height, uint32_t count) = 0;
  virtual void createAttachments(
      uint32_t width, uint32_t height, uint32_t count) = 0;
  virtual void createAttachmentsDescriptorSets() = 0;
  virtual void updateAttachmentsDescriptorSets() = 0;

  virtual void destroyAttachmentsDescriptorSets() = 0;
  virtual void destroyRenderResource() = 0;
  virtual void destroyAttachments() = 0;

  virtual void resize(uint32_t width, uint32_t height, uint32_t count) = 0;
};
} // namespace perEngine

#endif // TESTENGINE_IRENDEER_HPP
