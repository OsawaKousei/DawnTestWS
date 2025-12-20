#pragma once

#include "window_config.hpp"
#include <GLFW/glfw3.h>
#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <utility>

// Custom Deleter for GLFWwindow
struct WindowDeleter {
  void operator()(GLFWwindow *ptr) const;
};
using UniqueWindow = std::unique_ptr<GLFWwindow, WindowDeleter>;

class WindowService {
public:
  static auto create(const WindowConfig &config)
      -> tl::expected<std::unique_ptr<WindowService>, std::string>;

  ~WindowService();

  WindowService(const WindowService &) = delete;
  auto operator=(const WindowService &) -> WindowService & = delete;
  WindowService(WindowService &&) = delete;
  auto operator=(WindowService &&) -> WindowService & = delete;

  [[nodiscard]] auto getWindow() const -> GLFWwindow *;

  [[nodiscard]] auto shouldClose() const -> bool;
  auto pollEvents() const -> void;

  [[nodiscard]] auto getFramebufferSize() const -> std::pair<int, int>;

private:
  explicit WindowService(GLFWwindow *window);
  UniqueWindow window_;
};
