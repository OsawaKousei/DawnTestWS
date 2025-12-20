#include "application_service.hpp"
#include "glfw_wrapper.hpp"
#include "graphics_service.hpp"
#include "window_config.hpp"
#include "window_service.hpp"

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <fmt/core.h>
#include <webgpu/webgpu_cpp.h>

auto main() -> int {
  // 0. GlfwContext::create()
  auto glfwContextResult = GlfwContext::create();
  if (!glfwContextResult) {
    fmt::print(stderr, "Error: {}\n", glfwContextResult.error());
    return -1;
  }
  auto glfwContext = std::move(*glfwContextResult);

  const WindowConfig windowConfig = {.width = 800, .height = 600, .title = "Dawn WebGPU Triangle"};

  // 1. WindowService::create()
  auto windowResult = WindowService::create(windowConfig);
  if (!windowResult) {
    fmt::print(stderr, "Error: {}\n", windowResult.error());
    return -1;
  }
  auto windowService = std::move(*windowResult);

  // 2. GraphicsService::create()
  auto graphicsResult = GraphicsService::create();
  if (!graphicsResult) {
    fmt::print(stderr, "Error: {}\n", graphicsResult.error());
    return -1;
  }
  auto graphicsService = std::move(*graphicsResult);

  // 3. Surface生成 (Platform Dependent Glue Code)
  GLFWwindow *const glfwWindow = windowService->getWindow();
  const wgpu::Instance &instance = graphicsService->getInstance();

  // Note: Linux (X11) specific implementation
  wgpu::SurfaceSourceXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(glfwWindow);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  const wgpu::Surface surface = instance.CreateSurface(&surfaceDesc);

  if (!surface) {
    fmt::print(stderr, "Error: Failed to create WebGPU surface\n");
    return -1;
  }

  // 4. GraphicsService::initializeDevice()
  auto size = windowService->getFramebufferSize();
  auto initResult = graphicsService->initializeDevice(surface, size.first, size.second);
  if (!initResult) {
    fmt::print(stderr, "Error: {}\n", initResult.error());
    return -1;
  }

  // 5. ApplicationService::create() (Dependency Injection)
  auto appService =
      ApplicationService::create(std::move(windowService), std::move(graphicsService));

  appService->run();

  return 0;
}
