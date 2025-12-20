#include "application_service.hpp"
#include "graphics_service.hpp"
#include "window_service.hpp"

#include <fmt/core.h>

struct ApplicationService::Impl {
  std::unique_ptr<WindowService> windowService;
  std::unique_ptr<GraphicsService> graphicsService;
};

ApplicationService::ApplicationService(PrivateKey key, std::unique_ptr<WindowService> windowService,
                                       std::unique_ptr<GraphicsService> graphicsService)
    : impl_(std::make_unique<Impl>()) {
  impl_->windowService = std::move(windowService);
  impl_->graphicsService = std::move(graphicsService);
}

ApplicationService::~ApplicationService() = default;

auto ApplicationService::create(std::unique_ptr<WindowService> windowService,
                                std::unique_ptr<GraphicsService> graphicsService)
    -> std::unique_ptr<ApplicationService> {
  return std::make_unique<ApplicationService>(PrivateKey{}, std::move(windowService),
                                              std::move(graphicsService));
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

    // WebGPU イベント処理
    impl_->graphicsService->tick();

    // 描画
    impl_->graphicsService->render();
  }
}
