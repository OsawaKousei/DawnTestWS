#include "glfw_wrapper.hpp"

#include <GLFW/glfw3.h>

auto GlfwContext::create() -> tl::expected<std::unique_ptr<GlfwContext>, std::string> {
  // GLFW ライブラリの初期化
  if (glfwInit() == GLFW_FALSE) {
    return tl::make_unexpected("Failed to initialize GLFW");
  }
  return std::make_unique<GlfwContext>(PrivateKey{});
}

GlfwContext::GlfwContext(PrivateKey key) {
  // コンストラクタ時点では既に初期化済み
}

GlfwContext::~GlfwContext() {
  // デストラクタで確実に終了処理を行う
  glfwTerminate();
}
