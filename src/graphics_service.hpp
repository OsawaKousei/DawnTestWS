#pragma once

#include <GLFW/glfw3.h>
#include <dawn/dawn_proc.h>
#include <dawn/native/DawnNative.h>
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
   * @param window GLFWウィンドウへのポインタ
   * @return 成功した場合は GraphicsService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(GLFWwindow *window)
      -> tl::expected<std::unique_ptr<GraphicsService>, std::string>;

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

private:
  GraphicsService();

  auto initialize(GLFWwindow *window) -> tl::expected<void, std::string>;
  auto createPipeline() -> tl::expected<void, std::string>;

  DawnProcTable procs_ = {};
  std::unique_ptr<dawn::native::Instance> nativeInstance_;
  wgpu::Instance instance_;
  wgpu::Surface surface_;
  wgpu::Device device_;
  wgpu::RenderPipeline pipeline_;
  wgpu::TextureFormat preferredFormat_ = wgpu::TextureFormat::Undefined;
};
