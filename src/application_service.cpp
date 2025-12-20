#include "application_service.hpp"
#include "graphics_service.hpp"
#include "window_service.hpp"

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <fmt/core.h>

struct ApplicationService::Impl {
  std::unique_ptr<WindowService> windowService;
  std::unique_ptr<GraphicsService> graphicsService;
};

ApplicationService::ApplicationService() : impl_(std::make_unique<Impl>()) {}

ApplicationService::~ApplicationService() = default;

auto ApplicationService::create(const WindowConfig &config)
    -> tl::expected<std::unique_ptr<ApplicationService>, std::string> {
  auto app = std::unique_ptr<ApplicationService>(new ApplicationService());

  // 1. WindowService::create()
  auto windowResult = WindowService::create(config);
  if (!windowResult) {
    return tl::make_unexpected(windowResult.error());
  }
  app->impl_->windowService = std::move(*windowResult);

  // 2. GraphicsService::create() (Instance生成)
  auto graphicsResult = GraphicsService::create();
  if (!graphicsResult) {
    return tl::make_unexpected(graphicsResult.error());
  }
  app->impl_->graphicsService = std::move(*graphicsResult);

  // 3. Surface生成
  // WindowService からネイティブウィンドウ情報を取得
  GLFWwindow *const glfwWindow = app->impl_->windowService->getWindow();

  // GraphicsService から Instance を取得
  const wgpu::Instance &instance = app->impl_->graphicsService->getInstance();

  wgpu::SurfaceSourceXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(glfwWindow);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  const wgpu::Surface surface = instance.CreateSurface(&surfaceDesc);

  if (!surface) {
    return tl::make_unexpected("Failed to create WebGPU surface");
  }

  // 4. GraphicsService::initializeDevice()
  auto size = app->impl_->windowService->getFramebufferSize();
  auto initResult = app->impl_->graphicsService->initializeDevice(surface, size.first, size.second);
  if (!initResult) {
    return tl::make_unexpected(initResult.error());
  }

  return app;
}

auto ApplicationService::run() -> void {
  while (!impl_->windowService->shouldClose()) {
    // 入力処理
    impl_->windowService->pollEvents();

    // 状態同期 (resize)
    // Note: 簡易的な実装として、毎フレームサイズを取得して更新する
    // 本来はコールバック等で最適化すべきだが、Phase 1ではこれで十分
    auto size = impl_->windowService->getFramebufferSize();
    impl_->graphicsService->resize(size.first, size.second);

    // 描画
    impl_->graphicsService->render();
  }
}
