#include "glfw_context.hpp"

#include <GLFW/glfw3.h>

auto GlfwContext::create() -> tl::expected<std::unique_ptr<GlfwContext>, std::string> {
  if (glfwInit() == GLFW_FALSE) {
    return tl::make_unexpected("Failed to initialize GLFW");
  }
  return std::make_unique<GlfwContext>(PrivateKey{});
}

GlfwContext::GlfwContext(PrivateKey key) {}

GlfwContext::~GlfwContext() { glfwTerminate(); }
