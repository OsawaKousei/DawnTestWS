#include "graphics_service.hpp"

#include <GLFW/glfw3native.h>
#include <algorithm>
#include <fmt/core.h>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

namespace {
// シェーダーコード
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

auto GraphicsService::create(GLFWwindow *window)
    -> tl::expected<std::unique_ptr<GraphicsService>, std::string> {
  // privateコンストラクタにアクセスするために new を使用
  auto service = std::unique_ptr<GraphicsService>(new GraphicsService());
  auto result = service->initialize(window);
  if (!result) {
    return tl::make_unexpected(result.error());
  }
  return service;
}

auto GraphicsService::render() -> void {
  wgpu::SurfaceTexture surfaceTexture;
  surface_.GetCurrentTexture(&surfaceTexture);

  if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal) {
    return;
  }

  const wgpu::TextureView backbufferView = surfaceTexture.texture.CreateView();
  const wgpu::CommandEncoder encoder = device_.CreateCommandEncoder();

  constexpr wgpu::Color kClearColor = {.r = 0.1, .g = 0.2, .b = 0.3, .a = 1.0};

  wgpu::RenderPassColorAttachment colorAttachment;
  colorAttachment.view = backbufferView;
  colorAttachment.loadOp = wgpu::LoadOp::Clear;
  colorAttachment.storeOp = wgpu::StoreOp::Store;
  colorAttachment.clearValue = kClearColor;

  wgpu::RenderPassDescriptor renderPassDesc;
  renderPassDesc.colorAttachmentCount = 1;
  renderPassDesc.colorAttachments = &colorAttachment;

  const wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&renderPassDesc);
  pass.SetPipeline(pipeline_);
  pass.Draw(3);
  pass.End();

  const wgpu::CommandBuffer commands = encoder.Finish();
  device_.GetQueue().Submit(1, &commands);
  surface_.Present();
}

auto GraphicsService::resize(int width, int height) -> void {
  if (width <= 0 || height <= 0) {
    return;
  }

  wgpu::SurfaceConfiguration config = {};
  config.device = device_;
  config.format = preferredFormat_;
  config.usage = wgpu::TextureUsage::RenderAttachment;
  config.width = width;
  config.height = height;
  config.presentMode = wgpu::PresentMode::Fifo;
  config.alphaMode = wgpu::CompositeAlphaMode::Opaque;

  surface_.Configure(&config);
}

GraphicsService::GraphicsService() {}

auto GraphicsService::initialize(GLFWwindow *window) -> tl::expected<void, std::string> {
  // Dawn の初期化
  // wgpu::CreateInstance
  // は利用可能なバックエンド（Vulkan等）を自動的に選択してインスタンスを作成します。
  instance_ = wgpu::CreateInstance();
  if (!instance_) {
    return tl::make_unexpected("Failed to create WebGPU instance");
  }

  // サーフェスの作成
  wgpu::SurfaceSourceXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(window);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  surface_ = instance_.CreateSurface(&surfaceDesc);

  // Adapter Selection
  wgpu::RequestAdapterOptions options = {};
  options.compatibleSurface = surface_;
  options.powerPreference = wgpu::PowerPreference::HighPerformance;

  struct AdapterData {
    wgpu::Adapter adapter = nullptr;
    bool requestEnded = false;
  };
  AdapterData adapterData;

  auto onAdapterRequest = [](WGPURequestAdapterStatus status, WGPUAdapter adapter,
                             WGPUStringView message, void *userdata, void *userdata2) {
    auto *data = static_cast<AdapterData *>(userdata);
    if (status == WGPURequestAdapterStatus_Success) {
      data->adapter = wgpu::Adapter::Acquire(adapter);
    } else {
      std::string_view msg(message.data, message.length != WGPU_STRLEN
                                             ? message.length
                                             : (message.data ? strlen(message.data) : 0));
      fmt::print(stderr, "Could not get WebGPU adapter: {}\n", msg.empty() ? "Unknown error" : msg);
    }
    data->requestEnded = true;
  };

  // WGPURequestAdapterCallbackInfo 構造体を使用する
  WGPURequestAdapterCallbackInfo callbackInfo = {};
  callbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
  callbackInfo.callback = onAdapterRequest;
  callbackInfo.userdata1 = &adapterData;

  wgpuInstanceRequestAdapter(
      instance_.Get(), reinterpret_cast<const WGPURequestAdapterOptions *>(&options), callbackInfo);

  while (!adapterData.requestEnded) {
    instance_.ProcessEvents();
  }

  if (!adapterData.adapter) {
    return tl::make_unexpected("Failed to create WebGPU adapter");
  }

  wgpu::Adapter selectedAdapter = std::move(adapterData.adapter);

  wgpu::AdapterInfo info;
  selectedAdapter.GetInfo(&info);
  fmt::print("Selected Adapter: {}\n", std::string_view(info.device));

  wgpu::DeviceDescriptor deviceDesc = {};
  deviceDesc.SetUncapturedErrorCallback(
      [](const wgpu::Device &, wgpu::ErrorType type, wgpu::StringView message) -> void {
        fmt::print(stderr, "WebGPU Error: {} - {}\n", (int)type, (std::string_view)message);
      });

  deviceDesc.SetDeviceLostCallback(
      wgpu::CallbackMode::AllowSpontaneous,
      [](const wgpu::Device &, wgpu::DeviceLostReason reason, wgpu::StringView message) -> void {
        fmt::print(stderr, "WebGPU Device Lost: {} - {}\n", (int)reason, (std::string_view)message);
      });

  device_ = selectedAdapter.CreateDevice(&deviceDesc);

  // Surface Configuration
  wgpu::SurfaceCapabilities capabilities;
  surface_.GetCapabilities(selectedAdapter, &capabilities);
  const std::span formats(capabilities.formats, capabilities.formatCount);
  preferredFormat_ = formats.front();
  fmt::print("Selected Surface Format: {}\n", (int)preferredFormat_);

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(window, &width, &height);
  resize(width, height);

  // Pipeline Creation
  return createPipeline();
}

auto GraphicsService::createPipeline() -> tl::expected<void, std::string> {
  wgpu::ShaderSourceWGSL wgslDesc;
  wgslDesc.code = kShaderCode;
  wgpu::ShaderModuleDescriptor shaderModuleDesc;
  shaderModuleDesc.nextInChain = &wgslDesc;
  const wgpu::ShaderModule shaderModule = device_.CreateShaderModule(&shaderModuleDesc);

  wgpu::ColorTargetState colorTarget = {};
  colorTarget.format = preferredFormat_;

  wgpu::FragmentState fragmentState;
  fragmentState.module = shaderModule;
  fragmentState.entryPoint = "fs_main";
  fragmentState.targetCount = 1;
  fragmentState.targets = &colorTarget;

  wgpu::RenderPipelineDescriptor pipelineDesc;
  pipelineDesc.vertex.module = shaderModule;
  pipelineDesc.vertex.entryPoint = "vs_main";
  pipelineDesc.fragment = &fragmentState;
  pipelineDesc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;

  pipeline_ = device_.CreateRenderPipeline(&pipelineDesc);
  return {};
}
