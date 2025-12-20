#pragma once

#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <webgpu/webgpu_cpp.h>

/**
 * @brief グラフィックスサービス
 *
 * WebGPUを使用したレンダリングを担当します。
 */
class GraphicsService {
public:
  /**
   * @brief GraphicsService のインスタンスを作成します
   *
   * @return 成功した場合は GraphicsService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create() -> tl::expected<std::unique_ptr<GraphicsService>, std::string>;

  /**
   * @brief デバイスを初期化します
   *
   * @param surface WebGPUサーフェス
   * @param width 初期幅
   * @param height 初期高さ
   * @return 成功した場合は void、失敗した場合はエラーメッセージ
   */
  auto initializeDevice(wgpu::Surface surface, int width, int height)
      -> tl::expected<void, std::string>;

  /**
   * @brief WebGPUインスタンスを取得します
   *
   * @return WebGPUインスタンス
   */
  [[nodiscard]] auto getInstance() const -> const wgpu::Instance &;

  /**
   * @brief レンダリングを実行します
   */
  auto render() -> void;

  /**
   * @brief ウィンドウサイズ変更時の処理を行います
   *
   * @param width 新しい幅
   * @param height 新しい高さ
   */
  auto resize(int width, int height) -> void;

  /**
   * @brief イベントを処理します
   */
  auto tick() -> void;

private:
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  explicit GraphicsService(PrivateKey key);

private:
  auto createPipeline() -> tl::expected<void, std::string>;

  int currentWidth_ = 0;
  int currentHeight_ = 0;
  wgpu::Instance instance_;
  wgpu::Surface surface_;
  wgpu::Device device_;
  wgpu::RenderPipeline pipeline_;
  wgpu::TextureFormat preferredFormat_ = wgpu::TextureFormat::Undefined;
};
