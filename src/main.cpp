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
  // 0. GLFW ライブラリの初期化 (RAII)
  // アプリケーションの生存期間中、GLFW コンテキストを維持する
  auto glfwContextResult = GlfwContext::create();
  if (!glfwContextResult) {
    fmt::print(stderr, "Error: {}\n", glfwContextResult.error());
    return -1;
  }
  auto glfwContext = std::move(*glfwContextResult);

  const WindowConfig windowConfig = {.width = 800, .height = 600, .title = "Dawn WebGPU Triangle"};

  // 1. ウィンドウの作成
  // WebGPU 用の設定 (No API) でウィンドウを作成する
  auto windowResult = WindowService::create(windowConfig);
  if (!windowResult) {
    fmt::print(stderr, "Error: {}\n", windowResult.error());
    return -1;
  }
  auto windowService = std::move(*windowResult);

  // 2. WebGPU インスタンスの作成
  // WebGPU API のエントリーポイント
  auto graphicsResult = GraphicsService::create();
  if (!graphicsResult) {
    fmt::print(stderr, "Error: {}\n", graphicsResult.error());
    return -1;
  }
  auto graphicsService = std::move(*graphicsResult);

  // 3. サーフェスの作成 (プラットフォーム依存のグルーコード)
  // GLFW ウィンドウと WebGPU インスタンスを接続する
  GLFWwindow *const glfwWindow = windowService->getWindow();
  const wgpu::Instance &instance = graphicsService->getInstance();

  // Note: Linux (X11) 固有の実装
  // 将来的には他のプラットフォーム (Windows/macOS) への対応が必要になる可能性がある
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

  // 4. グラフィックスデバイスの初期化
  // アダプターの選択、デバイスの作成、パイプラインの構築を行う
  auto size = windowService->getFramebufferSize();
  auto initResult = graphicsService->initializeDevice(surface, size.first, size.second);
  if (!initResult) {
    fmt::print(stderr, "Error: {}\n", initResult.error());
    return -1;
  }

  // 5. アプリケーションサービスの作成と実行 (依存性の注入)
  // WindowService と GraphicsService の所有権を ApplicationService に委譲する
  auto appService =
      ApplicationService::create(std::move(windowService), std::move(graphicsService));

  // メインループの開始
  appService->run();

  return 0;
}
