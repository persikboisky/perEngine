//
// Created by kisly on 03.12.2026.
//

#ifndef TESTENGINE_RENDERER_V1_HPP
#define TESTENGINE_RENDERER_V1_HPP

#include "../../exports/macro.hpp"
#include "IRendeer.hpp"
#include <memory>

namespace perEngine {

class VImage;
class Engine;
class PipelineRegistry;
class DescriptorSetLayout;
class PER_ENGINE_API Renderer_v1 : public IRenderer {
protected:
  friend class RendererInterface;

public:
  static std::unique_ptr<Renderer_v1> create(
      const std::unique_ptr<Engine> &engine);

  ~Renderer_v1() override;

  Renderer_v1(const Renderer_v1 &) = delete;
  Renderer_v1 &operator=(const Renderer_v1 &) = delete;

private:
  explicit Renderer_v1(Engine *engine);

  void recordCmd(
      const vk::CommandBuffer &cmd, uint32_t index, vk::Rect2D area) override;

  void createRenderResource(
      uint32_t width, uint32_t height, uint32_t count) override;
  void createAttachments(
      uint32_t width, uint32_t height, uint32_t count) override;
  void createAttachmentsDescriptorSets() override;
  void updateAttachmentsDescriptorSets() override;
  void createSamplers();

  void destroyAttachmentsDescriptorSets() override;
  void destroyRenderResource() override;
  void destroyAttachments() override;
  void destroySamplers() const;

  void resize(uint32_t width, uint32_t height, uint32_t count) override;

  enum BINDINGS : uint32_t {
    ALBEDO = 0,
    NORMAL = 1,
    DEPTH = 2,
  };

  Engine *engine = nullptr;

  /// Samplers
  struct Samplers {
    vk::Sampler attachmentSampler;
  } samplers;

  /// GBuffer
  const vk::Format fAlbedoImageFormat = vk::Format::eR8G8B8A8Unorm;
  const vk::Format fNormalImageFormat = vk::Format::eR16G16B16A16Sfloat;
  const vk::Format fDepthImageFormat = vk::Format::eD32Sfloat;

  struct GBuffer {
    std::vector<std::unique_ptr<VImage>> albedoImages;
    std::vector<std::unique_ptr<VImage>> normalImages;
    std::vector<std::unique_ptr<VImage>> depthImages;

    std::vector<vk::ImageView> albedoImageViews;
    std::vector<vk::ImageView> normalImageViews;
    std::vector<vk::ImageView> depthImageViews;

    std::unique_ptr<DescriptorSetLayout> GBuffer_dst_layout;
    std::vector<vk::DescriptorSet> GBuffer_dst_sets;
  } gBuffer;

  /// finish
  const vk::Format fColorImageFormat = vk::Format::eR8G8B8A8Srgb;
  std::vector<std::unique_ptr<VImage>> fColorImages;
  std::vector<vk::ImageView> fColorImageViews;
};

} // namespace perEngine

#endif // TESTENGINE_RENDERER_V1_HPP
