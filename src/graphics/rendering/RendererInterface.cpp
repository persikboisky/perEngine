//
// Created by kisly on 03.12.2026.
//

#include "RendererInterface.hpp"
#include "Renderer_v1.hpp"
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <window/Window.hpp>
#define GLFW_INCLUDE_VULKAN
#include "vulkan/VImage.hpp"

#include <glfw/glfw3.h>

namespace perEngine {

std::unique_ptr<RendererInterface> RendererInterface::create(
    const std::unique_ptr<Engine> &engine,
    const std::unique_ptr<Window> &window) {
  return std::unique_ptr<RendererInterface>(
      new RendererInterface(engine.get(), window.get()));
}

RendererInterface::~RendererInterface() {
  engine->device.waitIdle();
  destroySyncObjects();
  destroySwapchain();
  destroySurface();
}

void RendererInterface::draw() {
  FrameSync &sync = frameSyncs[currentFrame];

  // 1. Ждем завершения текущего слота кадра (чтобы переиспользовать семафоры и
  // fence)
  (void)engine->device.waitForFences(
      1, &sync.inFlightFence, VK_TRUE, UINT64_MAX);

  // 2. Получаем индекс доступной картинки из Swapchain
  uint32_t imageIndex;
  // auto r = engine->device.acquireNextImageKHR(swapchain, UINT64_MAX,
  //                                             sync.imageAvailableSemaphore,
  //                                             VK_NULL_HANDLE, &imageIndex);
  auto result = engine->device.acquireNextImageKHR(
      swapchain, UINT64_MAX, sync.imageAvailableSemaphore, VK_NULL_HANDLE,
      &imageIndex);
  if (result == vk::Result::eErrorOutOfDateKHR) {
    engine->device.waitIdle();
    resize();
    return;
  }
  if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
    debug::THROW_ERR("failed to acquire swap chain image!");
  }

  // 3. КРИТИЧНО: Проверяем, не используется ли полученная картинка (и её
  // командный буфер) предыдущим кадром, который еще выполняется на GPU.
  if (imagesInFlight[imageIndex] != VK_NULL_HANDLE) {
    (void)engine->device.waitForFences(
        1, &imagesInFlight[imageIndex], VK_TRUE, UINT64_MAX);
  }

  // Помечаем, что теперь эта картинка и её командный буфер заняты текущим Fence
  imagesInFlight[imageIndex] = sync.inFlightFence;

  // 4. Сбрасываем Fence только после того, как все ожидания пройдены
  (void)engine->device.resetFences(1, &sync.inFlightFence);

  // 5. ПРОВЕРКА ФЛАГА И ОБНОВЛЕНИЕ КОМАНДНОГО БУФЕРА ДЛЯ ЭТОЙ КАРТИНКИ
  RendererCommand &cmd = rendererCommands[imageIndex];
  if (cmd.needsUpdate) {
    vkResetCommandBuffer(cmd.commandBuffer, 0);
    recordCmd(cmd.commandBuffer, imageIndex);

    cmd.needsUpdate = false; // Сбрасываем флаг в 0
  }

  // 6. Отправка в очередь
  auto submitInfo = vk::SubmitInfo();

  const vk::Semaphore waitSemaphores[] = {sync.imageAvailableSemaphore};
  constexpr vk::PipelineStageFlags waitStages[] = {
      vk::PipelineStageFlagBits::eTransfer};

  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;

  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers =
      &cmd.commandBuffer; // Буфер строго для этого imageIndex

  const vk::Semaphore signalSemaphores[] = {cmd.renderFinishedSemaphore};
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  if (engine->graphicsQueue_0.submit(1, &submitInfo, sync.inFlightFence) !=
      vk::Result::eSuccess) {
    debug::THROW_ERR("failed to submit draw command buffer!");
  }

  // 6. Презентация кадра на экран
  auto presentInfo = vk::PresentInfoKHR();
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &swapchain;
  presentInfo.pImageIndices = &imageIndex;

  try {
    result = engine->graphicsQueue_0.presentKHR(presentInfo);
  } catch (const vk::OutOfDateKHRError &) {
    goto resize;
  }

  if (result == vk::Result::eErrorOutOfDateKHR ||
      result == vk::Result::eSuboptimalKHR || window->event()->isResizable()) {
  resize:
    engine->device.waitIdle();
    resize();
  } else if (result != vk::Result::eSuccess) {
    debug::THROW_ERR("failed to present swap chain image!");
  }

  // 7. Переходим к следующему кадру в полете
  currentFrame = (currentFrame + 1) % Engine::MAX_FRAMES_IN_FLIGHT;
}

void RendererInterface::bind(const std::unique_ptr<Renderer_v1> &renderer) {
  this->renderer = renderer.get();
  this->renderer->createRenderResource(
      window->getWidth(), window->getHeight(), swapchainImages.size());
}

RendererInterface::RendererInterface(Engine *engine, const Window *window)
    : engine(engine), window(window) {
  createSurface();
  createSwapchain();
  createSyncObjects();
}

void RendererInterface::createSurface() {
  VkSurfaceKHR rawSurface;
  debug::Logger::vulkanCheck(glfwCreateWindowSurface(
      engine->instance, window->window, nullptr, &rawSurface));
  surface = rawSurface;
}

void RendererInterface::createSwapchain(vk::SwapchainKHR oldSwapchain) {
  auto createInfo = vk::SwapchainCreateInfoKHR();
  auto surfaceCapabilities =
      engine->physicalDevice.getSurfaceCapabilitiesKHR(surface);
  const auto formats = engine->physicalDevice.getSurfaceFormatsKHR(surface);

  bool flagColorSpace = false;
  for (const auto &_format : formats) {
    if (_format == presentFormat) {
      flagColorSpace = true;
      createInfo.imageColorSpace = _format.colorSpace;
      break;
    }
  }

  if (!flagColorSpace) {
    debug::THROW_ERR(
        "Swapchain creation failed: requested surface format and "
        "color space are not supported by the physical device.");
  }

  createInfo.flags = vk::SwapchainCreateFlagsKHR();
  createInfo.surface = surface;
  createInfo.minImageCount = imageCount;
  createInfo.imageFormat = presentFormat;
  createInfo.imageExtent.width = window->getWidth();
  createInfo.imageExtent.height = window->getHeight();
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage = vk::ImageUsageFlagBits::eTransferDst;
  createInfo.imageSharingMode = vk::SharingMode::eExclusive;
  createInfo.queueFamilyIndexCount = 0;
  createInfo.pQueueFamilyIndices = nullptr;
  createInfo.preTransform = surfaceCapabilities.currentTransform;
  createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;
  createInfo.oldSwapchain = oldSwapchain;

  try {
    swapchain = engine->device.createSwapchainKHR(createInfo);
  } catch (const vk::OutOfDateKHRError &err) {
    debug::THROW_ERR(
        std::format(
            "Swapchain is out of date during creation: {}", err.what()));
  } catch (const vk::SurfaceLostKHRError &err) {
    debug::THROW_ERR(std::format("Window surface lost: {}", err.what()));
  } catch (const vk::SystemError &err) {
    debug::THROW_ERR(
        std::format(
            "Critical Vulkan error during swapchain creation: {}", err.what()));
  }

  swapchainImages = engine->device.getSwapchainImagesKHR(swapchain);
}

void RendererInterface::createSyncObjects() {
  frameSyncs =
      std::vector<FrameSync>(Engine::MAX_FRAMES_IN_FLIGHT, FrameSync{});
  rendererCommands =
      std::vector<RendererCommand>(swapchainImages.size(), RendererCommand{});
  imagesInFlight.resize(swapchainImages.size());

  auto semaphoreCreateInfo = vk::SemaphoreCreateInfo();
  semaphoreCreateInfo.flags = vk::SemaphoreCreateFlags();

  auto fenceCreateInfo = vk::FenceCreateInfo();
  fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;

  auto cmdAllocInfo = vk::CommandBufferAllocateInfo();
  cmdAllocInfo.commandBufferCount = 1;
  cmdAllocInfo.commandPool = engine->g_cmdPool;
  cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;

  for (auto &fSyncs : frameSyncs) {
    fSyncs.inFlightFence = engine->device.createFence(fenceCreateInfo);
    fSyncs.imageAvailableSemaphore =
        engine->device.createSemaphore(semaphoreCreateInfo);
  }

  for (auto &rCommands : rendererCommands) {
    rCommands.commandBuffer =
        engine->device.allocateCommandBuffers(cmdAllocInfo)[0];
    rCommands.renderFinishedSemaphore =
        engine->device.createSemaphore(semaphoreCreateInfo);
    rCommands.needsUpdate = true;
  }
}

void RendererInterface::destroySyncObjects() {
  for (auto &fSyncs : frameSyncs) {
    engine->device.destroySemaphore(fSyncs.imageAvailableSemaphore);
    engine->device.destroyFence(fSyncs.inFlightFence);
  }

  for (auto &rCommands : rendererCommands) {
    engine->device.freeCommandBuffers(
        engine->g_cmdPool, 1, &rCommands.commandBuffer);
    engine->device.destroySemaphore(rCommands.renderFinishedSemaphore);
  }

  imagesInFlight.clear();
}

void RendererInterface::recordCmd(
    const vk::CommandBuffer &cmd, const uint32_t index) const {
  vk::Rect2D area = {};
  area.extent.width = window->getWidth();
  area.extent.height = window->getHeight();
  area.offset.x = 0;
  area.offset.y = 0;

  auto cmdBeginInfo = vk::CommandBufferBeginInfo();
  cmdBeginInfo.flags = vk::CommandBufferUsageFlags();
  cmd.begin(cmdBeginInfo);

  renderer->recordCmd(cmd, index, area);

  auto barrier = vk::ImageMemoryBarrier2();
  barrier.srcAccessMask = vk::AccessFlagBits2::eNone;
  barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
  barrier.oldLayout = vk::ImageLayout::eUndefined;
  barrier.newLayout = vk::ImageLayout::eTransferDstOptimal;
  barrier.srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
  barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
  barrier.image = swapchainImages[index];
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.layerCount = 1;
  barrier.subresourceRange.levelCount = 1;

  auto dependencyInfo = vk::DependencyInfo();
  dependencyInfo.imageMemoryBarrierCount = 1;
  dependencyInfo.pImageMemoryBarriers = &barrier;
  cmd.pipelineBarrier2(dependencyInfo);

  vk::ImageCopy imageCopy = {};
  imageCopy.srcOffset = 0;
  imageCopy.dstOffset = 0;
  imageCopy.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
  imageCopy.dstSubresource.mipLevel = 0;
  imageCopy.dstSubresource.layerCount = 1;
  imageCopy.dstSubresource.baseArrayLayer = 0;
  imageCopy.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
  imageCopy.srcSubresource.mipLevel = 0;
  imageCopy.srcSubresource.layerCount = 1;
  imageCopy.srcSubresource.baseArrayLayer = 0;
  imageCopy.extent.width = window->getWidth();
  imageCopy.extent.height = window->getHeight();
  imageCopy.extent.depth = 1;
  cmd.copyImage(
      renderer->fColorImages[index]->image,
      vk::ImageLayout::eTransferSrcOptimal, swapchainImages[index],
      vk::ImageLayout::eTransferDstOptimal, 1, &imageCopy);

  // constexpr vk::ClearColorValue colorValue = {1.f, 0.f, 0.f, 1.f};
  // auto subresourceRange = vk::ImageSubresourceRange();
  // subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  // subresourceRange.baseMipLevel = 0;
  // subresourceRange.levelCount = 1;
  // subresourceRange.baseArrayLayer = 0;
  // subresourceRange.layerCount = 1;
  // cmd.clearColorImage(
  //     swapchainImages[index], vk::ImageLayout::eTransferDstOptimal,
  //     &colorValue, 1, &subresourceRange);

  barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
  barrier.dstAccessMask = vk::AccessFlagBits2::eNone;
  barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
  barrier.newLayout = vk::ImageLayout::ePresentSrcKHR;
  barrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
  barrier.dstStageMask = vk::PipelineStageFlagBits2::eBottomOfPipe;
  cmd.pipelineBarrier2(dependencyInfo);
  cmd.end();
}

void RendererInterface::resize() {
  destroySyncObjects();

  int w, h;
  getRenderSize(w, h);

  vk::SwapchainKHR oldSwapchain = swapchain;
  createSwapchain(oldSwapchain);

  engine->device.destroySwapchainKHR(oldSwapchain);
  createSyncObjects();

  renderer->resize(w, h, swapchainImages.size());
}

void RendererInterface::getRenderSize(int &w, int &h) const {
  glfwGetFramebufferSize(window->window, &w, &h);
  while (w == 0 || h == 0) {
    glfwGetFramebufferSize(window->window, &w, &h);
    glfwWaitEvents();
  }
}

void RendererInterface::destroySwapchain() const {
  engine->device.destroySwapchainKHR(swapchain);
}

void RendererInterface::destroySurface() const {
  engine->instance.destroySurfaceKHR(surface);
}
} // namespace perEngine
