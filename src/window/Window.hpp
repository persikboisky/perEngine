//
// Created by kisly on 05.08.2026.
//

#ifndef PER_ENGINE_WINDOW_HPP
#define PER_ENGINE_WINDOW_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <string>

#define MAX_KEY_CODE 360
#define MAX_MOUSE_KEY_CODE 12

struct GLFWwindow;
namespace perEngine {
enum class KEY : unsigned int;
enum class MOUSE_BUTTON : unsigned int;

/**
 * @brief Configuration parameters for creating a window.
 */
struct WindowCreateInfo {
  int width = 800;  ///< Initial window width in pixels.
  int height = 600; ///< Initial window height in pixels.

  bool fullscreen = false; ///< Launch the window in fullscreen mode.
  bool resizable = false;  ///< Allow the user to resize the window.
  bool windowFocus = true; ///< Give input focus to the window upon creation.
  bool windowDecorate =
      true; ///< Enable window decorations (border, title bar, close button).

  // std::string title = "coreGL";
  std::string title = "perEngine"; ///< Window title text.
  std::string pathToIcon;          ///< File path to the window icon (optional).
};

/**
 * @brief Manages the application window and its native context.
 */
class PER_ENGINE_API Window {
protected:
  friend class IRenderer;
  friend class RendererInterface;

private:
  class PER_ENGINE_API Event {
  protected:
    friend class Window;

  private:
    explicit Event(GLFWwindow *window);

  public:
    ~Event();

    /**
     * @brief Checks if a keyboard key is currently being held down.
     * @param key The keyboard key code to check.
     * @return True if the key is pressed, false otherwise.
     */
    bool getStateKey(const KEY &key) const;

    /**
     * @brief Checks if a keyboard key was pressed during the current frame.
     * @param key The keyboard key code to check.
     * @return True only on the frame the key transitions from up to down.
     */
    bool getDownKey(const KEY &key) const;

    /**
     * @brief Checks if a keyboard key was released during the current frame.
     * @param key The keyboard key code to check.
     * @return True only on the frame the key transitions from down to up.
     */
    bool getUpKey(const KEY &key) const;

    /**
     * @brief Checks if a mouse button is currently being held down.
     * @param key The mouse button code to check.
     * @return True if the button is pressed, false otherwise.
     */
    bool getStateMouseKey(const MOUSE_BUTTON &key) const;

    /**
     * @brief Checks if a mouse button was pressed during the current frame.
     * @param key The mouse button code to check.
     * @return True only on the frame the button transitions from up to down.
     */
    bool getDownMouseKey(const MOUSE_BUTTON &key) const;

    /**
     * @brief Checks if a mouse button was released during the current frame.
     * @param key The mouse button code to check.
     * @return True only on the frame the button transitions from down to up.
     */
    bool getUpMouseKey(const MOUSE_BUTTON &key) const;

    /**
     * @brief Checks if the window has been requested to close.
     * @return True if the close flag is set, false otherwise.
     */
    bool isClose() const;

    /**
     * @brief Checks if the window was resized since the last update.
     * @return True if a resize event occurred, false otherwise.
     */
    bool isResizable() const;

    /**
     * @brief Polls pending window events and updates input key states for the
     * current frame.
     */
    void update();

  private:
    GLFWwindow *window = nullptr;

    bool *keys = nullptr;
    bool *saveKeys = nullptr;
    bool *mouseKeys = nullptr;
    bool *mouseSaveKeys = nullptr;
    bool flagResizable = false;

    static void callbackKey(GLFWwindow *window, int key, int scancode,
                            int action, int mods);
    static void callbackMouseKey(GLFWwindow *window, int key, int action,
                                 int mods);
    static void callbackWindowResize(GLFWwindow *window, int width, int height);
  };

public:
  /**
   * @brief Creates and initializes a new window instance.
   * @param info Configuration parameters for the window. Uses default values if
   * omitted.
   * @return A unique pointer to the created Window instance.
   * @throws debug::Logger If GLFW initialization or window creation fails.
   */
  static std::unique_ptr<Window> create(const WindowCreateInfo &info = {});

  /**
   * @brief Destroys the window and cleans up associated resources.
   */
  ~Window();

  /**
   * @brief Signals the window to close.
   */
  void close() const;

  /**
   * @brief Sets the title text of the window.
   * @param title New title string.
   */
  void setTitle(const std::string &title) const;

  /**
   * @brief Sets the window icon from an image file.
   * @param path File path to the icon image.
   */
  void setIcon(const std::string &path) const;

  /**
   * @brief Switches between fullscreen and windowed modes.
   * @note Automatically saves and restores window size and position when
   * toggling modes.
   * @param fullscreen True for fullscreen mode, false for windowed mode.
   */
  void setFullscreen(bool fullscreen);

  /**
   * @brief Resizes the window to the specified dimensions.
   * @param width New width in pixels.
   * @param height New height in pixels.
   */
  void setSize(int width, int height) const;

  void setWidth(int width) const;

  void setHeight(int height) const;

  /**
   * @brief Checks if the window is currently in fullscreen mode.
   * @return True if fullscreen, false if windowed.
   */
  bool isFullscreen() const;

  /**
   * @brief Returns the current width of the window in pixels.
   * @return Window width.
   */
  int getWidth() const;

  /**
   * @brief Returns the current height of the window in pixels.
   * @return Window height.
   */
  int getHeight() const;

  /**
   * @brief Returns the event handler associated with this window.
   * @return Raw pointer to the Window::Event instance.
   */
  std::shared_ptr<Event> event() const;

private:
  explicit Window(const WindowCreateInfo &info);

  GLFWwindow *window = nullptr;
  std::shared_ptr<Event> ptrEvent = nullptr;

  int width = 0;
  int height = 0;
  int posX = 0;
  int posY = 0;

  int saveWidth = 0;
  int saveHeight = 0;
  int savePosX = 0;
  int savePosY = 0;

  bool fullscreen = false;
};

} // namespace perEngine

#endif // PER_ENGINE_WINDOW_HPP
