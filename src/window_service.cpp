#include "window_service.hpp"

void WindowDeleter::operator()(GLFWwindow *ptr) const {
  if (ptr != nullptr) {
    // ウィンドウリソースの解放
    glfwDestroyWindow(ptr);
  }
}

auto WindowService::create(const WindowConfig &config)
    -> tl::expected<std::unique_ptr<WindowService>, std::string> {
  // クライアントAPIを使用しない（WebGPU用）
  // OpenGL コンテキストを作成しないように指示
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  // フレームバッファを透明にする (必要に応じて)
  glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

  // NOLINTNEXTLINE(misc-const-correctness)
  GLFWwindow *const rawWindow =
      glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
  if (rawWindow == nullptr) {
    // ウィンドウ作成失敗時は GLFW 全体を終了させる必要はないが、
    // ここでは呼び出し元にエラーを通知する
    return tl::make_unexpected("Failed to create GLFW window");
  }

  return std::make_unique<WindowService>(PrivateKey{}, rawWindow);
}

WindowService::~WindowService() {
  window_.reset(); // ウィンドウを先に破棄 (WindowDeleter が呼ばれる)
}

auto WindowService::getWindow() const -> GLFWwindow * { return window_.get(); }

auto WindowService::shouldClose() const -> bool {
  return glfwWindowShouldClose(window_.get()) != GLFW_FALSE;
}

auto WindowService::pollEvents() const -> void { glfwPollEvents(); }

auto WindowService::getFramebufferSize() const -> std::pair<int, int> {
  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(window_.get(), &width, &height);
  return {width, height};
}

WindowService::WindowService(PrivateKey key, GLFWwindow *window) : window_(window) {}
