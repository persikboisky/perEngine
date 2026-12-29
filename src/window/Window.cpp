//
// Created by kisly on 21.11.2026.
//

#include "Window.hpp"
#include "types/keys.hpp"
#include <GLFW/glfw3.h>
#include <cstring>
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <format>
#include <image/Image.hpp>

namespace perEngine {

static int convertKeyCode(const KEY &keyCode);
static int convertMouseKeyCode(const MOUSE_BUTTON &keyCode);

Window::Event::Event(GLFWwindow *window)
    : window(window), keys(new bool[MAX_KEY_CODE]),
      saveKeys(new bool[MAX_KEY_CODE]), mouseKeys(new bool[MAX_MOUSE_KEY_CODE]),
      mouseSaveKeys(new bool[MAX_MOUSE_KEY_CODE]) {

  std::memset(saveKeys, false, MAX_KEY_CODE);
  std::memset(mouseKeys, false, MAX_MOUSE_KEY_CODE);
  std::memset(keys, false, MAX_KEY_CODE);
  std::memset(mouseKeys, false, MAX_MOUSE_KEY_CODE);

  glfwSetKeyCallback(window, callbackKey);
  glfwSetMouseButtonCallback(window, callbackMouseKey);
  glfwSetFramebufferSizeCallback(window, callbackWindowResize);
}

Window::Event::~Event() {
  delete[] keys;
  delete[] saveKeys;
  delete[] mouseKeys;
  delete[] mouseSaveKeys;
}

bool Window::Event::getStateKey(const KEY &key) const {
  return this->keys[convertKeyCode(key)];
}

bool Window::Event::getDownKey(const KEY &key) const {
  if (const unsigned int keyCode = convertKeyCode(key);
      keys[static_cast<unsigned int>(keyCode)] &&
      saveKeys[static_cast<unsigned int>(keyCode)] == false)
    return true;
  return false;
}

bool Window::Event::getUpKey(const KEY &key) const {
  if (const unsigned int keyCode = convertKeyCode(key);
      keys[static_cast<unsigned int>(keyCode)] == false &&
      saveKeys[static_cast<unsigned int>(keyCode)])
    return true;
  return false;
}
bool Window::Event::getStateMouseKey(const MOUSE_BUTTON &key) const {
  return mouseKeys[convertMouseKeyCode(key)];
}

bool Window::Event::getDownMouseKey(const MOUSE_BUTTON &key) const {
  if (const unsigned int keyCode = convertMouseKeyCode(key);
      mouseKeys[static_cast<unsigned int>(keyCode)] &&
      mouseSaveKeys[static_cast<unsigned int>(keyCode)] == false)
    return true;
  return false;
}

bool Window::Event::getUpMouseKey(const MOUSE_BUTTON &key) const {
  if (const unsigned int keyCode = convertMouseKeyCode(key);
      mouseKeys[static_cast<unsigned int>(keyCode)] &&
      mouseSaveKeys[static_cast<unsigned int>(keyCode)] == false)
    return true;
  return false;
}

void Window::Event::update() {
  flagResizable = false;
  memcpy(saveKeys, keys, MAX_KEY_CODE);
  memcpy(mouseSaveKeys, mouseKeys, MAX_MOUSE_KEY_CODE);
}

bool Window::Event::isClose() const { return glfwWindowShouldClose(window); }

bool Window::Event::isResizable() const { return flagResizable; }

void Window::Event::callbackKey(
    GLFWwindow *window,
    const int key,
    int scancode,
    const int action,
    int mods) {
  if (key <= MAX_KEY_CODE)
    return;

  const auto ptrWindow =
      static_cast<Window *>(glfwGetWindowUserPointer(window));
  if (action == GLFW_PRESS) {
    ptrWindow->ptrEvent->keys[key] = true;
  } else if (action == GLFW_RELEASE) {
    ptrWindow->ptrEvent->keys[key] = false;
  }
}

void Window::Event::callbackMouseKey(
    GLFWwindow *window, const int key, const int action, int mods) {
  if (key <= MAX_MOUSE_KEY_CODE)
    return;

  const auto ptrWindow =
      static_cast<Window *>(glfwGetWindowUserPointer(window));
  if (action == GLFW_PRESS) {
    ptrWindow->ptrEvent->mouseKeys[key] = true;
  } else if (action == GLFW_RELEASE) {
    ptrWindow->ptrEvent->mouseKeys[key] = false;
  }
}

void Window::Event::callbackWindowResize(
    GLFWwindow *window, const int width, const int height) {
  const auto ptrWindow =
      static_cast<Window *>(glfwGetWindowUserPointer(window));
  ptrWindow->width = width;
  ptrWindow->height = height;
  ptrWindow->ptrEvent->flagResizable = true;
}

std::unique_ptr<Window> Window::create(const WindowCreateInfo &info) {
  return std::unique_ptr<Window>(new Window(info));
}

Window::~Window() { glfwDestroyWindow(window); }

void Window::close() const {
  glfwSetWindowShouldClose(this->window, GLFW_TRUE);
}

void Window::setTitle(const std::string &title) const {
  glfwSetWindowTitle(this->window, title.c_str());
}

void Window::setIcon(const std::string &path) const {
  try {
    const ImageLoaderInfo info = {
        .type = IMAGE_LOADER_TYPE::FORCED_RGBA,
        .path = path,
        .flipVertically = false};
    const auto loader = ImageLoader::load(info);
    GLFWimage image = {};
    image.pixels = loader->getData();
    image.width = loader->getWidth();
    image.height = loader->getHeight();
    glfwSetWindowIcon(window, 1, &image);
  } catch (debug::Logger &e) {
    debug::PRINT_WAR(std::format("{}\nfor window", e.what_str()));
  }
}

void Window::setFullscreen(const bool fullscreen) {
  if (fullscreen == isFullscreen())
    return;

  this->fullscreen = fullscreen;

  if (fullscreen) {
    glfwGetWindowPos(window, &this->savePosX, &this->savePosY);
    glfwGetWindowSize(window, &this->saveWidth, &this->saveHeight);

    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *mode = glfwGetVideoMode(monitor);
    glfwSetWindowMonitor(
        window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
  } else {
    glfwSetWindowMonitor(
        window, nullptr, savePosX, savePosY, saveWidth, saveHeight, 0);
    glfwSetWindowPos(window, this->savePosX, this->savePosY);
    glfwSetWindowSize(window, this->saveWidth, this->saveHeight);
  }
}

void Window::setSize(const int width, const int height) const {
  glfwSetWindowSize(window, width, height);
}

void Window::setWidth(const int width) const {
  glfwSetWindowSize(window, width, height);
}

void Window::setHeight(const int height) const {
  glfwSetWindowSize(window, width, height);
}

bool Window::isFullscreen() const { return fullscreen; }

int Window::getWidth() const { return width; }

int Window::getHeight() const { return height; }

std::shared_ptr<Window::Event> Window::event() const { return ptrEvent; }

Window::Window(const WindowCreateInfo &info)
    : width(info.width), height(info.height) {
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, info.resizable ? GLFW_TRUE : GLFW_FALSE);
  window = glfwCreateWindow(
      info.width, info.height, info.title.c_str(), nullptr, nullptr);

  if (window == nullptr) {
    debug::THROW_ERR(std::format("create window, title: {}", info.title));
  }

  if (Engine::isEngineDebugEnabled()) {
    debug::PRINT_D(
        std::format(
            "Window created, title: {}, width: {}, height: {}", info.title,
            width, height));
  }

  glfwSetWindowUserPointer(window, this);
  ptrEvent = std::shared_ptr<Event>(new Event(window));

  if (!info.pathToIcon.empty())
    setIcon(info.pathToIcon);

  setFullscreen(info.fullscreen);
}

static int convertKeyCode(const KEY &keyCode) {
  switch (keyCode) {
  case KEY::F1:
    return GLFW_KEY_F1;
  case KEY::F2:
    return GLFW_KEY_F2;
  case KEY::F3:
    return GLFW_KEY_F3;
  case KEY::F4:
    return GLFW_KEY_F4;
  case KEY::F5:
    return GLFW_KEY_F5;
  case KEY::F6:
    return GLFW_KEY_F6;
  case KEY::F7:
    return GLFW_KEY_F7;
  case KEY::F8:
    return GLFW_KEY_F8;
  case KEY::F9:
    return GLFW_KEY_F9;
  case KEY::F10:
    return GLFW_KEY_F10;
  case KEY::F11:
    return GLFW_KEY_F11;
  case KEY::F12:
    return GLFW_KEY_F12;
  case KEY::PRINT_SCREEN:
    return GLFW_KEY_PRINT_SCREEN;
  case KEY::SCROLL_LOCK:
    return GLFW_KEY_SCROLL_LOCK;
  case KEY::PAUSE:
    return GLFW_KEY_PAUSE;
  case KEY::K_1:
    return GLFW_KEY_1;
  case KEY::K_2:
    return GLFW_KEY_2;
  case KEY::K_3:
    return GLFW_KEY_3;
  case KEY::K_4:
    return GLFW_KEY_4;
  case KEY::K_5:
    return GLFW_KEY_5;
  case KEY::K_6:
    return GLFW_KEY_6;
  case KEY::K_7:
    return GLFW_KEY_7;
  case KEY::K_8:
    return GLFW_KEY_8;
  case KEY::K_9:
    return GLFW_KEY_9;
  case KEY::K_0:
    return GLFW_KEY_0;
  case KEY::Q:
    return GLFW_KEY_Q;
  case KEY::W:
    return GLFW_KEY_W;
  case KEY::E:
    return GLFW_KEY_E;
  case KEY::R:
    return GLFW_KEY_R;
  case KEY::T:
    return GLFW_KEY_T;
  case KEY::Y:
    return GLFW_KEY_Y;
  case KEY::U:
    return GLFW_KEY_U;
  case KEY::I:
    return GLFW_KEY_I;
  case KEY::O:
    return GLFW_KEY_O;
  case KEY::P:
    return GLFW_KEY_P;
  case KEY::A:
    return GLFW_KEY_A;
  case KEY::S:
    return GLFW_KEY_S;
  case KEY::D:
    return GLFW_KEY_D;
  case KEY::F:
    return GLFW_KEY_F;
  case KEY::G:
    return GLFW_KEY_G;
  case KEY::H:
    return GLFW_KEY_H;
  case KEY::J:
    return GLFW_KEY_J;
  case KEY::K:
    return GLFW_KEY_K;
  case KEY::L:
    return GLFW_KEY_L;
  case KEY::Z:
    return GLFW_KEY_Z;
  case KEY::X:
    return GLFW_KEY_X;
  case KEY::C:
    return GLFW_KEY_C;
  case KEY::V:
    return GLFW_KEY_V;
  case KEY::B:
    return GLFW_KEY_B;
  case KEY::N:
    return GLFW_KEY_N;
  case KEY::M:
    return GLFW_KEY_M;
  case KEY::SPACE:
    return GLFW_KEY_SPACE;
  case KEY::ESCAPE:
    return GLFW_KEY_ESCAPE;
  case KEY::LEFT_SHIFT:
    return GLFW_KEY_LEFT_SHIFT;
  case KEY::LEFT_CONTROL:
    return GLFW_KEY_LEFT_CONTROL;
  default:
    return 0;
  }
}

static int convertMouseKeyCode(const MOUSE_BUTTON &keyCode) {
  switch (keyCode) {
  case MOUSE_BUTTON::BUTTON_1:
    return GLFW_MOUSE_BUTTON_1;
  case MOUSE_BUTTON::BUTTON_2:
    return GLFW_MOUSE_BUTTON_2;
  case MOUSE_BUTTON::BUTTON_3:
    return GLFW_MOUSE_BUTTON_3;
  case MOUSE_BUTTON::BUTTON_4:
    return GLFW_MOUSE_BUTTON_4;
  case MOUSE_BUTTON::BUTTON_5:
    return GLFW_MOUSE_BUTTON_5;
  case MOUSE_BUTTON::BUTTON_6:
    return GLFW_MOUSE_BUTTON_6;
  case MOUSE_BUTTON::BUTTON_7:
    return GLFW_MOUSE_BUTTON_7;
  case MOUSE_BUTTON::BUTTON_8:
    return GLFW_MOUSE_BUTTON_8;
  case MOUSE_BUTTON::BUTTON_LAST:
    return GLFW_MOUSE_BUTTON_LAST;
  case MOUSE_BUTTON::BUTTON_LEFT:
    return GLFW_MOUSE_BUTTON_LEFT;
  case MOUSE_BUTTON::BUTTON_RIGHT:
    return GLFW_MOUSE_BUTTON_RIGHT;
  case MOUSE_BUTTON::BUTTON_MIDDLE:
  default:
    return GLFW_MOUSE_BUTTON_MIDDLE;
  }
}

} // namespace perEngine
