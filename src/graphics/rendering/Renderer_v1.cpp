//
// Created by kisly on 03.12.2026.
//

#include <vulkan/VImage.hpp>

#include "Renderer_v1.hpp"

#include "../pipelines/DescriptorSetLayout.hpp"
#include "engine/Engine.hpp"
#include "graphics/pipelines/PipelineRegistry.hpp"

#include <debug/Logger.hpp>

namespace perEngine {

std::unique_ptr<Renderer_v1> Renderer_v1::create(
    const std::unique_ptr<Engine> &engine) {
  return std::unique_ptr<Renderer_v1>(new Renderer_v1(engine.get()));
}

Renderer_v1::~Renderer_v1() { Renderer_v1::destroyRenderResource(); }

Renderer_v1::Renderer_v1(Engine *engine) : engine(engine) {}

void Renderer_v1::recordCmd(
    const vk::CommandBuffer &cmd, uint32_t index, vk::Rect2D area) {

  /// G-PASS
  {
    enum AttachmentTypes {
      ALBEDO = 0,
      NORMAL = 1,
      DEPTH = 2,
    };

    vk::ImageMemoryBarrier2 barrier[3] = {};

    // albedo
    barrier[ALBEDO] = vk::ImageMemoryBarrier2();
    barrier[ALBEDO].image = gBuffer.albedoImages[index]->image;
    barrier[ALBEDO].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    barrier[ALBEDO].subresourceRange.baseMipLevel = 0;
    barrier[ALBEDO].subresourceRange.levelCount = 1;
    barrier[ALBEDO].subresourceRange.baseArrayLayer = 0;
    barrier[ALBEDO].subresourceRange.layerCount = 1;
    barrier[ALBEDO].srcAccessMask = vk::AccessFlagBits2::eNone;
    barrier[ALBEDO].dstAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite;
    barrier[ALBEDO].oldLayout = vk::ImageLayout::eUndefined;
    barrier[ALBEDO].newLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier[ALBEDO].srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
    barrier[ALBEDO].dstStageMask =
        vk::PipelineStageFlagBits2::eColorAttachmentOutput;

    // normal
    barrier[NORMAL] = vk::ImageMemoryBarrier2();
    barrier[NORMAL].image = gBuffer.normalImages[index]->image;
    barrier[NORMAL].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    barrier[NORMAL].subresourceRange.baseMipLevel = 0;
    barrier[NORMAL].subresourceRange.levelCount = 1;
    barrier[NORMAL].subresourceRange.baseArrayLayer = 0;
    barrier[NORMAL].subresourceRange.layerCount = 1;
    barrier[NORMAL].srcAccessMask = vk::AccessFlagBits2::eNone;
    barrier[NORMAL].dstAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite;
    barrier[NORMAL].oldLayout = vk::ImageLayout::eUndefined;
    barrier[NORMAL].newLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier[NORMAL].srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
    barrier[NORMAL].dstStageMask =
        vk::PipelineStageFlagBits2::eColorAttachmentOutput;

    // depth
    barrier[DEPTH] = vk::ImageMemoryBarrier2();
    barrier[DEPTH].image = gBuffer.depthImages[index]->image;
    barrier[DEPTH].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eDepth;
    barrier[DEPTH].subresourceRange.baseMipLevel = 0;
    barrier[DEPTH].subresourceRange.levelCount = 1;
    barrier[DEPTH].subresourceRange.baseArrayLayer = 0;
    barrier[DEPTH].subresourceRange.layerCount = 1;
    barrier[DEPTH].srcAccessMask = vk::AccessFlagBits2::eNone;
    barrier[DEPTH].dstAccessMask =
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite |
        vk::AccessFlagBits2::eDepthStencilAttachmentRead;
    barrier[DEPTH].oldLayout = vk::ImageLayout::eUndefined;
    barrier[DEPTH].newLayout = vk::ImageLayout::eDepthAttachmentOptimal;
    barrier[DEPTH].srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
    barrier[DEPTH].dstStageMask =
        vk::PipelineStageFlagBits2::eEarlyFragmentTests |
        vk::PipelineStageFlagBits2::eLateFragmentTests;

    auto dGBuffer = vk::DependencyInfo();
    dGBuffer.imageMemoryBarrierCount = 3;
    dGBuffer.pImageMemoryBarriers = barrier;
    cmd.pipelineBarrier2(dGBuffer);

    // begin rendering
    vk::RenderingAttachmentInfo attachmentsInfos[3];
    attachmentsInfos[ALBEDO] = vk::RenderingAttachmentInfo();
    attachmentsInfos[ALBEDO].imageView = gBuffer.albedoImageViews[index];
    attachmentsInfos[ALBEDO].imageLayout =
        vk::ImageLayout::eColorAttachmentOptimal;
    attachmentsInfos[ALBEDO].clearValue.color = {0.f, 0.f, 0.f, 1.f};
    attachmentsInfos[ALBEDO].loadOp = vk::AttachmentLoadOp::eClear;
    attachmentsInfos[ALBEDO].storeOp = vk::AttachmentStoreOp::eStore;
    attachmentsInfos[ALBEDO].resolveImageLayout = vk::ImageLayout::eUndefined;
    attachmentsInfos[ALBEDO].resolveImageView = VK_NULL_HANDLE;

    attachmentsInfos[NORMAL] = vk::RenderingAttachmentInfo();
    attachmentsInfos[NORMAL].imageView = gBuffer.normalImageViews[index];
    attachmentsInfos[NORMAL].imageLayout =
        vk::ImageLayout::eColorAttachmentOptimal;
    attachmentsInfos[NORMAL].clearValue.color = {0.f, 0.f, 0.f, 1.f};
    attachmentsInfos[NORMAL].loadOp = vk::AttachmentLoadOp::eClear;
    attachmentsInfos[NORMAL].storeOp = vk::AttachmentStoreOp::eStore;
    attachmentsInfos[NORMAL].resolveImageLayout = vk::ImageLayout::eUndefined;
    attachmentsInfos[NORMAL].resolveImageView = VK_NULL_HANDLE;

    attachmentsInfos[DEPTH] = vk::RenderingAttachmentInfo();
    attachmentsInfos[DEPTH].imageView = gBuffer.depthImageViews[index];
    attachmentsInfos[DEPTH].imageLayout =
        vk::ImageLayout::eDepthAttachmentOptimal;
    attachmentsInfos[DEPTH].clearValue.depthStencil =
        vk::ClearDepthStencilValue{1.f, 0};
    attachmentsInfos[DEPTH].loadOp = vk::AttachmentLoadOp::eClear;
    attachmentsInfos[DEPTH].storeOp = vk::AttachmentStoreOp::eStore;
    attachmentsInfos[DEPTH].resolveImageLayout = vk::ImageLayout::eUndefined;
    attachmentsInfos[DEPTH].resolveImageView = VK_NULL_HANDLE;

    auto renderingInfo = vk::RenderingInfo();
    renderingInfo.colorAttachmentCount = 2;
    renderingInfo.pColorAttachments = attachmentsInfos;
    renderingInfo.pDepthAttachment = &attachmentsInfos[2];
    renderingInfo.pStencilAttachment = VK_NULL_HANDLE;
    renderingInfo.flags = vk::RenderingFlagBits();
    renderingInfo.layerCount = 1;
    renderingInfo.viewMask = 0;
    renderingInfo.renderArea = area;
    cmd.beginRendering(renderingInfo);

    cmd.endRendering();

    // albedo
    barrier[ALBEDO].image = gBuffer.albedoImages[index]->image;
    barrier[ALBEDO].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    barrier[ALBEDO].subresourceRange.baseMipLevel = 0;
    barrier[ALBEDO].subresourceRange.levelCount = 1;
    barrier[ALBEDO].subresourceRange.baseArrayLayer = 0;
    barrier[ALBEDO].subresourceRange.layerCount = 1;
    barrier[ALBEDO].srcAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite;
    barrier[ALBEDO].dstAccessMask = vk::AccessFlagBits2::eShaderSampledRead;
    barrier[ALBEDO].oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier[ALBEDO].newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    barrier[ALBEDO].srcStageMask =
        vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    barrier[ALBEDO].dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;

    // normal
    barrier[NORMAL].image = gBuffer.normalImages[index]->image;
    barrier[NORMAL].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    barrier[NORMAL].subresourceRange.baseMipLevel = 0;
    barrier[NORMAL].subresourceRange.levelCount = 1;
    barrier[NORMAL].subresourceRange.baseArrayLayer = 0;
    barrier[NORMAL].subresourceRange.layerCount = 1;
    barrier[NORMAL].srcAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite;
    barrier[NORMAL].dstAccessMask = vk::AccessFlagBits2::eShaderSampledRead;
    barrier[NORMAL].oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier[NORMAL].newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    barrier[NORMAL].srcStageMask =
        vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    barrier[NORMAL].dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;

    // depth
    barrier[DEPTH].image = gBuffer.depthImages[index]->image;
    barrier[DEPTH].subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eDepth;
    barrier[DEPTH].subresourceRange.baseMipLevel = 0;
    barrier[DEPTH].subresourceRange.levelCount = 1;
    barrier[DEPTH].subresourceRange.baseArrayLayer = 0;
    barrier[DEPTH].subresourceRange.layerCount = 1;
    barrier[DEPTH].srcAccessMask =
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite |
        vk::AccessFlagBits2::eDepthStencilAttachmentRead;
    barrier[DEPTH].dstAccessMask = vk::AccessFlagBits2::eShaderSampledRead;
    barrier[DEPTH].oldLayout = vk::ImageLayout::eDepthAttachmentOptimal;
    barrier[DEPTH].newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    barrier[DEPTH].srcStageMask =
        vk::PipelineStageFlagBits2::eEarlyFragmentTests |
        vk::PipelineStageFlagBits2::eLateFragmentTests;
    barrier[DEPTH].dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
    cmd.pipelineBarrier2(dGBuffer);
  }

  // pos-processing-pass
  auto fColorImageViewsBarrier = vk::ImageMemoryBarrier2();
  fColorImageViewsBarrier.image = fColorImages[index]->image;
  fColorImageViewsBarrier.subresourceRange.aspectMask =
      vk::ImageAspectFlagBits::eColor;
  fColorImageViewsBarrier.subresourceRange.baseMipLevel = 0;
  fColorImageViewsBarrier.subresourceRange.levelCount = 1;
  fColorImageViewsBarrier.subresourceRange.baseArrayLayer = 0;
  fColorImageViewsBarrier.subresourceRange.layerCount = 1;
  fColorImageViewsBarrier.srcAccessMask = vk::AccessFlagBits2::eNone;
  fColorImageViewsBarrier.dstAccessMask =
      vk::AccessFlagBits2::eColorAttachmentWrite;
  fColorImageViewsBarrier.oldLayout = vk::ImageLayout::eUndefined;
  fColorImageViewsBarrier.newLayout = vk::ImageLayout::eColorAttachmentOptimal;
  fColorImageViewsBarrier.srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
  fColorImageViewsBarrier.dstStageMask =
      vk::PipelineStageFlagBits2::eColorAttachmentOutput;
  fColorImageViewsBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  fColorImageViewsBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

  auto fColorDependencyInfo = vk::DependencyInfo();
  fColorDependencyInfo.imageMemoryBarrierCount = 1;
  fColorDependencyInfo.pImageMemoryBarriers = &fColorImageViewsBarrier;
  cmd.pipelineBarrier2(fColorDependencyInfo);

  auto renderingAttachmentInfo = vk::RenderingAttachmentInfo();
  renderingAttachmentInfo.imageView = fColorImageViews[index];
  renderingAttachmentInfo.imageLayout =
      vk::ImageLayout::eColorAttachmentOptimal;
  renderingAttachmentInfo.clearValue.color = {1.f, 0.f, 0.f, 1.f};
  renderingAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
  renderingAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
  renderingAttachmentInfo.resolveImageLayout = vk::ImageLayout::eUndefined;
  renderingAttachmentInfo.resolveImageView = VK_NULL_HANDLE;

  auto renderingInfo = vk::RenderingInfo();
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments = &renderingAttachmentInfo;
  renderingInfo.pDepthAttachment = VK_NULL_HANDLE;
  renderingInfo.pStencilAttachment = VK_NULL_HANDLE;
  renderingInfo.flags = vk::RenderingFlagBits();
  renderingInfo.layerCount = 1;
  renderingInfo.viewMask = 0;
  renderingInfo.renderArea = area;
  cmd.beginRendering(renderingInfo);

  // post-proccesing

  cmd.endRendering();

  fColorImageViewsBarrier.srcAccessMask =
      vk::AccessFlagBits2::eColorAttachmentWrite;
  fColorImageViewsBarrier.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
  fColorImageViewsBarrier.oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
  fColorImageViewsBarrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
  fColorImageViewsBarrier.srcStageMask =
      vk::PipelineStageFlagBits2::eColorAttachmentOutput;
  fColorImageViewsBarrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
  cmd.pipelineBarrier2(fColorDependencyInfo);
}

void Renderer_v1::createRenderResource(
    const uint32_t width, const uint32_t height, const uint32_t count) {
  createAttachments(width, height, count);
  createAttachmentsDescriptorSets();
  updateAttachmentsDescriptorSets();
}

void Renderer_v1::createAttachments(
    const uint32_t width, const uint32_t height, const uint32_t count) {
  fColorImages.reserve(count);
  gBuffer.albedoImages.reserve(count);
  gBuffer.depthImages.reserve(count);
  gBuffer.normalImages.reserve(count);

  fColorImageViews.reserve(count);
  gBuffer.albedoImageViews.reserve(count);
  gBuffer.depthImageViews.reserve(count);
  gBuffer.normalImageViews.reserve(count);

  auto imageViewCreateInfo = vk::ImageViewCreateInfo();
  imageViewCreateInfo.flags = vk::ImageViewCreateFlagBits();
  imageViewCreateInfo.viewType = vk::ImageViewType::e2D;
  imageViewCreateInfo.components.a = vk::ComponentSwizzle::eIdentity;
  imageViewCreateInfo.components.r = vk::ComponentSwizzle::eIdentity;
  imageViewCreateInfo.components.g = vk::ComponentSwizzle::eIdentity;
  imageViewCreateInfo.components.b = vk::ComponentSwizzle::eIdentity;
  imageViewCreateInfo.subresourceRange.aspectMask =
      vk::ImageAspectFlagBits::eColor;
  imageViewCreateInfo.subresourceRange.baseMipLevel = 0;
  imageViewCreateInfo.subresourceRange.levelCount = 1;
  imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
  imageViewCreateInfo.subresourceRange.layerCount = 1;

  for (uint32_t i = 0; i < count; i++) {
    // finish color attachment
    fColorImages.emplace_back(
        VImage::createColorAttachment(
            engine, width, height, fColorImageFormat,
            vk::ImageUsageFlagBits::eTransferSrc));

    imageViewCreateInfo.format = fColorImageFormat;
    imageViewCreateInfo.subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    imageViewCreateInfo.image = fColorImages[i]->image;
    fColorImageViews.emplace_back(
        engine->device.createImageView(imageViewCreateInfo));

    // albedo attachment
    gBuffer.albedoImages.emplace_back(
        VImage::createColorAttachment(
            engine, width, height, fAlbedoImageFormat,
            vk::ImageUsageFlagBits::eSampled));

    imageViewCreateInfo.format = fAlbedoImageFormat;
    imageViewCreateInfo.image = gBuffer.albedoImages[i]->image;
    imageViewCreateInfo.subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    gBuffer.albedoImageViews.emplace_back(
        engine->device.createImageView(imageViewCreateInfo));

    // normal attachment
    gBuffer.normalImages.emplace_back(
        VImage::createColorAttachment(
            engine, width, height, fNormalImageFormat,
            vk::ImageUsageFlagBits::eSampled));

    imageViewCreateInfo.image = gBuffer.normalImages[i]->image;
    imageViewCreateInfo.format = fNormalImageFormat;
    imageViewCreateInfo.subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eColor;
    gBuffer.normalImageViews.emplace_back(
        engine->device.createImageView(imageViewCreateInfo));

    // depth attachment
    gBuffer.depthImages.emplace_back(
        VImage::createDepthAttachment(
            engine, width, height, fDepthImageFormat,
            vk::ImageUsageFlagBits::eSampled));

    imageViewCreateInfo.image = gBuffer.depthImages[i]->image;
    imageViewCreateInfo.subresourceRange.aspectMask =
        vk::ImageAspectFlagBits::eDepth;
    imageViewCreateInfo.format = fDepthImageFormat;
    gBuffer.depthImageViews.emplace_back(
        engine->device.createImageView(imageViewCreateInfo));
  }
}

void Renderer_v1::createAttachmentsDescriptorSets() {
  // DSlayout
  vk::DescriptorSetLayoutBinding bindings[3] = {};
  bindings[ALBEDO].binding = static_cast<uint32_t>(ALBEDO);
  bindings[ALBEDO].descriptorCount = 1;
  bindings[ALBEDO].stageFlags = vk::ShaderStageFlagBits::eFragment;
  bindings[ALBEDO].descriptorType = vk::DescriptorType::eSampledImage;

  bindings[NORMAL].binding = static_cast<uint32_t>(NORMAL);
  bindings[NORMAL].descriptorCount = 1;
  bindings[NORMAL].stageFlags = vk::ShaderStageFlagBits::eFragment;
  bindings[NORMAL].descriptorType = vk::DescriptorType::eSampledImage;

  bindings[DEPTH].binding = DEPTH;
  bindings[DEPTH].descriptorCount = 1;
  bindings[DEPTH].stageFlags = vk::ShaderStageFlagBits::eFragment;
  bindings[DEPTH].descriptorType = vk::DescriptorType::eSampledImage;

  auto descriptorSetLayoutCreateInfo = vk::DescriptorSetLayoutCreateInfo();
  descriptorSetLayoutCreateInfo.flags = vk::DescriptorSetLayoutCreateFlags();
  descriptorSetLayoutCreateInfo.bindingCount = 3;
  descriptorSetLayoutCreateInfo.pBindings = bindings;

  try {
    gBuffer.GBuffer_dst_layout =
        engine->pipelineRegistry->acquireDescriptorSetLayout(
            descriptorSetLayoutCreateInfo);

    const std::vector dstSLayouts(
        gBuffer.albedoImages.size(), gBuffer.GBuffer_dst_layout->getDescriptorSetLayout());

    auto descriptorSetAllocateInfo = vk::DescriptorSetAllocateInfo();
    descriptorSetAllocateInfo.descriptorPool = engine->descriptorPool;
    descriptorSetAllocateInfo.descriptorSetCount = gBuffer.albedoImages.size();
    descriptorSetAllocateInfo.pSetLayouts = dstSLayouts.data();

    gBuffer.GBuffer_dst_sets =
        engine->device.allocateDescriptorSets(descriptorSetAllocateInfo);

  } catch (...) {
    debug::THROW_ERR("Failed create GBuffer descriptor set");
  }
}

void Renderer_v1::updateAttachmentsDescriptorSets() {
  for (uint32_t i = 0; i < gBuffer.albedoImages.size(); i++) {
    std::vector writeDescriptorSets(3, vk::WriteDescriptorSet{});
    std::vector imageInfos(3, vk::DescriptorImageInfo{});

    imageInfos[ALBEDO].imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    imageInfos[ALBEDO].imageView = gBuffer.albedoImageViews[i];

    imageInfos[DEPTH].imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    imageInfos[DEPTH].imageView = gBuffer.depthImageViews[i];

    imageInfos[NORMAL].imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    imageInfos[NORMAL].imageView = gBuffer.normalImageViews[i];

    writeDescriptorSets[ALBEDO].descriptorCount = 1;
    writeDescriptorSets[ALBEDO].descriptorType =
        vk::DescriptorType::eSampledImage;
    writeDescriptorSets[ALBEDO].dstArrayElement = 0;
    writeDescriptorSets[ALBEDO].dstBinding = ALBEDO;
    writeDescriptorSets[ALBEDO].dstSet = gBuffer.GBuffer_dst_sets[i];
    writeDescriptorSets[ALBEDO].pBufferInfo = nullptr;
    writeDescriptorSets[ALBEDO].pImageInfo = &imageInfos[ALBEDO];

    writeDescriptorSets[DEPTH].descriptorCount = 1;
    writeDescriptorSets[DEPTH].descriptorType =
        vk::DescriptorType::eSampledImage;
    writeDescriptorSets[DEPTH].dstArrayElement = 0;
    writeDescriptorSets[DEPTH].dstBinding = DEPTH;
    writeDescriptorSets[DEPTH].dstSet = gBuffer.GBuffer_dst_sets[i];
    writeDescriptorSets[DEPTH].pBufferInfo = nullptr;
    writeDescriptorSets[DEPTH].pImageInfo = &imageInfos[DEPTH];

    writeDescriptorSets[NORMAL].descriptorCount = 1;
    writeDescriptorSets[NORMAL].descriptorType =
        vk::DescriptorType::eSampledImage;
    writeDescriptorSets[NORMAL].dstArrayElement = 0;
    writeDescriptorSets[NORMAL].dstBinding = NORMAL;
    writeDescriptorSets[NORMAL].dstSet = gBuffer.GBuffer_dst_sets[i];
    writeDescriptorSets[NORMAL].pBufferInfo = nullptr;
    writeDescriptorSets[NORMAL].pImageInfo = &imageInfos[NORMAL];

    engine->device.updateDescriptorSets(
        3, writeDescriptorSets.data(), 0, nullptr);
  }
}

void Renderer_v1::createSamplers() {
  auto samplerInfo = vk::SamplerCreateInfo();
  samplerInfo.magFilter = vk::Filter::eNearest;
  samplerInfo.minFilter = vk::Filter::eNearest;

  samplerInfo.addressModeU = vk::SamplerAddressMode::eClampToEdge;
  samplerInfo.addressModeV = vk::SamplerAddressMode::eClampToEdge;
  samplerInfo.addressModeW = vk::SamplerAddressMode::eClampToEdge;

  samplerInfo.mipmapMode = vk::SamplerMipmapMode::eNearest;
  samplerInfo.mipLodBias = 0.0f;
  samplerInfo.minLod = 0.0f;
  samplerInfo.maxLod = 0.0f;

  samplerInfo.anisotropyEnable = vk::False;
  samplerInfo.maxAnisotropy = 1.0f;
  samplerInfo.compareEnable = vk::False;
  samplerInfo.compareOp = vk::CompareOp::eAlways;

  samplerInfo.unnormalizedCoordinates = vk::False;

  samplers.attachmentSampler = engine->device.createSampler(samplerInfo);
}

void Renderer_v1::destroyAttachmentsDescriptorSets() {
  engine->device.freeDescriptorSets(
      engine->descriptorPool, gBuffer.GBuffer_dst_sets);
}

void Renderer_v1::destroyAttachments() {
  for (uint32_t i = 0; i < fColorImageViews.size(); i++) {
    engine->device.destroyImageView(fColorImageViews[i]);
    engine->device.destroyImageView(gBuffer.albedoImageViews[i]);
    engine->device.destroyImageView(gBuffer.normalImageViews[i]);
    engine->device.destroyImageView(gBuffer.depthImageViews[i]);
  }

  fColorImageViews.clear();
  gBuffer.albedoImageViews.clear();
  gBuffer.normalImageViews.clear();
  gBuffer.depthImageViews.clear();

  fColorImages.clear();
  gBuffer.albedoImages.clear();
  gBuffer.normalImages.clear();
  gBuffer.depthImages.clear();
}

void Renderer_v1::destroySamplers() const {
  engine->device.destroySampler(samplers.attachmentSampler);
}

void Renderer_v1::destroyRenderResource() {
  destroyAttachmentsDescriptorSets();
  destroyAttachments();
  destroySamplers();
}

void Renderer_v1::resize(
    const uint32_t width, const uint32_t height, const uint32_t count) {
  destroyRenderResource();
  createRenderResource(width, height, count);
}

} // namespace perEngine
