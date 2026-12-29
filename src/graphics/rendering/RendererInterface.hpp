//
// Created by kisly on 03.12.2026.
//

#ifndef PER_ENGINE_RENDERER_INTERFACE_HPP
#define PER_ENGINE_RENDERER_INTERFACE_HPP

#include "../../exports/macro.hpp"
#include <memory>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace perEngine {

class Window;
class Engine;
class Renderer_v1;

class PER_ENGINE_API RendererInterface {
public:
  static std::unique_ptr<RendererInterface> create(
      const std::unique_ptr<Engine> &engine,
      const std::unique_ptr<Window> &window);

  ~RendererInterface();

  void draw();

  void bind(const std::unique_ptr<Renderer_v1> &renderer);

private:
  RendererInterface(Engine *engine, const Window *window);

  Renderer_v1 *renderer = nullptr;

  // settings
  const uint32_t imageCount = 3;
  const vk::Format presentFormat = vk::Format::eR8G8B8A8Srgb;
  const vk::PresentModeKHR presentMode = vk::PresentModeKHR::eFifo;

  // system ptr
  Engine *engine;
  const Window *window;

  // resource
  vk::SurfaceKHR surface;
  vk::SwapchainKHR swapchain;
  std::vector<vk::Image> swapchainImages;

  // sync objects
  struct FrameSync {
    vk::Semaphore imageAvailableSemaphore;
    vk::Fence inFlightFence;
  };

  struct RendererCommand {
    vk::CommandBuffer commandBuffer;
    vk::Semaphore renderFinishedSemaphore;
    bool needsUpdate = true;
  };

  std::vector<FrameSync> frameSyncs;
  std::vector<RendererCommand> rendererCommands;
  std::vector<vk::Fence> imagesInFlight;
  uint32_t currentFrame = 0;

  // funcs
  void createSurface();
  void createSwapchain(vk::SwapchainKHR oldSwapchain = VK_NULL_HANDLE);
  void createSyncObjects();

  void destroySwapchain() const;
  void destroySurface() const;
  void destroySyncObjects();

  void recordCmd(const vk::CommandBuffer &cmd, uint32_t index) const;

  void resize();

  void getRenderSize(int &w, int &h) const;
};

} // namespace perEngine

#endif // PER_ENGINE_RENDERER_INTERFACE_HPP
