#include "application_service.hpp"
#include "graphics_service.hpp"
#include "window_service.hpp"

#include <fmt/core.h>

/**
 * @brief ApplicationService の実装詳細を保持する構造体 (Pimpl イディオム)
 */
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
  // PrivateKey を渡してコンストラクタを呼び出す
  return std::make_unique<ApplicationService>(PrivateKey{}, std::move(windowService),
                                              std::move(graphicsService));
}

auto ApplicationService::run() -> void {
  // メインループ: ウィンドウが閉じられるまで継続
  while (!impl_->windowService->shouldClose()) {
    // 1. 入力イベントの処理 (キーボード、マウスなど)
    impl_->windowService->pollEvents();

    // 2. ウィンドウサイズとグラフィックスコンテキストの同期
    // Note: 簡易的な実装として、毎フレームサイズを取得して更新する
    // 本来はコールバック等で最適化すべきだが、Phase 1ではこれで十分
    auto size = impl_->windowService->getFramebufferSize();
    impl_->graphicsService->resize(size.first, size.second);

    // 3. WebGPU 内部イベントの処理 (非同期コールバックの実行など)
    impl_->graphicsService->tick();

    // 4. 描画コマンドの発行と画面更新
    impl_->graphicsService->render();
  }
}
