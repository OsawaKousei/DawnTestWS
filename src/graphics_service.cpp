#include "graphics_service.hpp"

#include <algorithm>
#include <cstring>
#include <fmt/core.h>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

namespace {
// シェーダーコード (WGSL)
// 頂点シェーダー: 三角形の頂点座標を定義
// フラグメントシェーダー: 赤っぽい色を出力
constexpr const char *kShaderCode = R"(
    @vertex
    fn vs_main(@builtin(vertex_index) in_vertex_index: u32) -> @builtin(position) vec4<f32> {
        var pos = array<vec2<f32>, 3>(
            vec2<f32>(0.0, 0.5),
            vec2<f32>(-0.5, -0.5),
            vec2<f32>(0.5, -0.5)
        );
        return vec4<f32>(pos[in_vertex_index], 0.0, 1.0);
    }
    @fragment
    fn fs_main() -> @location(0) vec4<f32> {
        return vec4<f32>(1.0, 0.5, 0.3, 1.0);
    }
)";
} // namespace

auto GraphicsService::create() -> tl::expected<std::unique_ptr<GraphicsService>, std::string> {
  auto service = std::make_unique<GraphicsService>(PrivateKey{});

  // Dawn (WebGPU 実装) のインスタンスを作成
  // これが WebGPU API のエントリーポイントとなる
  service->instance_ = wgpu::CreateInstance();
  if (!service->instance_) {
    return tl::make_unexpected("Failed to create WebGPU instance");
  }

  return service;
}

auto GraphicsService::initializeDevice(wgpu::Surface surface, int width, int height)
    -> tl::expected<void, std::string> {
  surface_ = surface;

  // 1. アダプターの要求 (物理デバイスの選択)
  wgpu::RequestAdapterOptions options = {};
  options.compatibleSurface = surface_;
  options.powerPreference = wgpu::PowerPreference::HighPerformance; // 高性能GPUを優先

  struct AdapterData {
    wgpu::Adapter adapter = nullptr;
    bool requestEnded = false;
  };
  AdapterData adapterData;

  // アダプター要求完了時のコールバック
  auto onAdapterRequest = [](WGPURequestAdapterStatus status, WGPUAdapter adapter,
                             WGPUStringView message, void *userdata, void *userdata2) -> void {
    auto *data = static_cast<AdapterData *>(userdata);
    if (status == WGPURequestAdapterStatus_Success) {
      data->adapter = wgpu::Adapter::Acquire(adapter);
    } else {
      size_t length = message.length;
      if (length == WGPU_STRLEN) {
        length = message.data ? strlen(message.data) : 0;
      }
      const std::string_view msg(message.data, length);
      fmt::print(stderr, "Could not get WebGPU adapter: {}\n", msg.empty() ? "Unknown error" : msg);
    }
    data->requestEnded = true;
  };

  // WGPURequestAdapterCallbackInfo 構造体を使用してコールバックを設定
  WGPURequestAdapterCallbackInfo callbackInfo = {};
  callbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
  callbackInfo.callback = onAdapterRequest;
  callbackInfo.userdata1 = &adapterData;

  // 非同期でアダプターを要求
  wgpuInstanceRequestAdapter(
      instance_.Get(), &static_cast<const WGPURequestAdapterOptions &>(options), callbackInfo);

  // コールバックが完了するまで待機 (簡易的な同期化)
  while (!adapterData.requestEnded) {
    instance_.ProcessEvents();
  }

  if (!adapterData.adapter) {
    return tl::make_unexpected("Failed to create WebGPU adapter");
  }

  const wgpu::Adapter selectedAdapter = std::move(adapterData.adapter);

  wgpu::AdapterInfo info;
  selectedAdapter.GetInfo(&info);
  fmt::print("Selected Adapter: {}\n", std::string_view(info.device));

  // 2. デバイスの要求 (論理デバイスの作成)
  wgpu::DeviceDescriptor deviceDesc = {};
  // エラー発生時のコールバックを設定
  deviceDesc.SetUncapturedErrorCallback(
      [](const wgpu::Device &, wgpu::ErrorType type, wgpu::StringView message) -> void {
        fmt::print(stderr, "WebGPU Error: {} - {}\n", (int)type, (std::string_view)message);
      });

  // デバイスロスト時のコールバックを設定
  deviceDesc.SetDeviceLostCallback(
      wgpu::CallbackMode::AllowSpontaneous,
      [](const wgpu::Device &, wgpu::DeviceLostReason reason, wgpu::StringView message) -> void {
        fmt::print(stderr, "WebGPU Device Lost: {} - {}\n", (int)reason, (std::string_view)message);
      });

  device_ = selectedAdapter.CreateDevice(&deviceDesc);

  // 3. サーフェス設定 (スワップチェーンの構成)
  wgpu::SurfaceCapabilities capabilities;
  surface_.GetCapabilities(selectedAdapter, &capabilities);
  const std::span formats(capabilities.formats, capabilities.formatCount);

  // 優先するフォーマットを探す (BGRA8Unorm または RGBA8Unorm)
  preferredFormat_ = formats.front();
  for (const auto format : formats) {
    if (format == wgpu::TextureFormat::BGRA8Unorm || format == wgpu::TextureFormat::RGBA8Unorm) {
      preferredFormat_ = format;
      break;
    }
  }

  fmt::print("Selected Surface Format: {}\n", (int)preferredFormat_);

  // 初期サイズでスワップチェーンを構成
  resize(width, height);

  // 4. パイプラインの作成
  return createPipeline();
}

auto GraphicsService::getInstance() const -> const wgpu::Instance & { return instance_; }

auto GraphicsService::render() -> void {
  // 次のフレームのテクスチャを取得
  wgpu::SurfaceTexture surfaceTexture;
  surface_.GetCurrentTexture(&surfaceTexture);

  if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal) {
    // ウィンドウ最小化時などは描画をスキップ
    return;
  }

  const wgpu::TextureView backbufferView = surfaceTexture.texture.CreateView();
  const wgpu::CommandEncoder encoder = device_.CreateCommandEncoder();

  // 背景クリア色 (濃い青)
  constexpr wgpu::Color kClearColor = {.r = 0.1, .g = 0.2, .b = 0.3, .a = 1.0};

  // レンダーパスの設定
  wgpu::RenderPassColorAttachment colorAttachment;
  colorAttachment.view = backbufferView;
  colorAttachment.loadOp = wgpu::LoadOp::Clear;   // 描画前にクリア
  colorAttachment.storeOp = wgpu::StoreOp::Store; // 描画結果を保存
  colorAttachment.clearValue = kClearColor;

  wgpu::RenderPassDescriptor renderPassDesc;
  renderPassDesc.colorAttachmentCount = 1;
  renderPassDesc.colorAttachments = &colorAttachment;

  // コマンドの記録開始
  const wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&renderPassDesc);
  pass.SetPipeline(pipeline_);
  pass.Draw(3); // 3頂点 (三角形1つ) を描画
  pass.End();

  // コマンドバッファの生成とキューへの送信
  const wgpu::CommandBuffer commands = encoder.Finish();
  device_.GetQueue().Submit(1, &commands);

  // 画面への表示
  surface_.Present();
}

auto GraphicsService::resize(int width, int height) -> void {
  if (width <= 0 || height <= 0) {
    return;
  }

  if (width == currentWidth_ && height == currentHeight_) {
    return;
  }

  currentWidth_ = width;
  currentHeight_ = height;

  // スワップチェーンの再構成
  wgpu::SurfaceConfiguration config = {};
  config.device = device_;
  config.format = preferredFormat_;
  config.usage = wgpu::TextureUsage::RenderAttachment;
  config.width = width;
  config.height = height;
  config.presentMode = wgpu::PresentMode::Fifo; // VSync 有効
  config.alphaMode = wgpu::CompositeAlphaMode::Opaque;

  surface_.Configure(&config);
}

auto GraphicsService::tick() -> void { instance_.ProcessEvents(); }

GraphicsService::GraphicsService(PrivateKey key) {}

auto GraphicsService::createPipeline() -> tl::expected<void, std::string> {
  // シェーダーモジュールの作成
  wgpu::ShaderSourceWGSL wgslDesc;
  wgslDesc.code = kShaderCode;
  wgpu::ShaderModuleDescriptor shaderModuleDesc;
  shaderModuleDesc.nextInChain = &wgslDesc;
  const wgpu::ShaderModule shaderModule = device_.CreateShaderModule(&shaderModuleDesc);

  // カラーターゲットの設定 (ブレンドモードなど)
  wgpu::ColorTargetState colorTarget = {};
  colorTarget.format = preferredFormat_;

  // フラグメントステージの設定
  wgpu::FragmentState fragmentState;
  fragmentState.module = shaderModule;
  fragmentState.entryPoint = "fs_main";
  fragmentState.targetCount = 1;
  fragmentState.targets = &colorTarget;

  // パイプライン記述子の作成
  wgpu::RenderPipelineDescriptor pipelineDesc;
  pipelineDesc.vertex.module = shaderModule;
  pipelineDesc.vertex.entryPoint = "vs_main";
  pipelineDesc.fragment = &fragmentState;
  pipelineDesc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;

  pipeline_ = device_.CreateRenderPipeline(&pipelineDesc);
  return {};
}
