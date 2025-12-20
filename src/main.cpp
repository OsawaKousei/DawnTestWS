// clang-format off
#include <dawn/dawn_proc.h>
#include <dawn/native/DawnNative.h>
#include <iostream>
#include <vector>
#include <webgpu/webgpu_cpp.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
// clang-format on

const char *shaderCode = R"(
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

int main() {
  if (!glfwInit())
    return -1;

  // GLFW設定
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE); // 32bit Visual対策

  // 1. ウィンドウ作成 (Surface作成のために先に必要)
  GLFWwindow *window = glfwCreateWindow(800, 600, "Dawn WebGPU Triangle", nullptr, nullptr);
  if (!window) {
    glfwTerminate();
    return -1;
  }

  // Dawn初期化
  DawnProcTable procs = dawn::native::GetProcs();
  dawnProcSetProcs(&procs);
  auto nativeInstance = std::make_unique<dawn::native::Instance>();

  // wgpu::Instance ラッパー作成
  wgpu::Instance instance = wgpu::Instance(nativeInstance->Get());

  // 2. Surfaceの作成 (Adapter選択の「前」に行うのが重要)
  wgpu::SurfaceSourceXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(window);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  wgpu::Surface surface = instance.CreateSurface(&surfaceDesc);

  // 【重要】ウィンドウをマップさせる
  glfwShowWindow(window);
  glfwPollEvents();

  // 3. アダプタの検索と選択 (ここが修正の肝)
  // Surfaceと互換性があり、かつパフォーマンスが高い(Discrete GPU)ものを探す
  wgpu::RequestAdapterOptions options = {};
  options.compatibleSurface = surface; // このSurfaceに描画できるものを優先

  auto nativeAdapters = nativeInstance->EnumerateAdapters(&options);
  wgpu::Adapter selectedAdapter;
  bool found = false;

  // 戦略: DiscreteGPU (NVIDIA/Radeon等) を最優先で探す
  for (auto &nativeAdapter : nativeAdapters) {
    wgpu::Adapter adapter = wgpu::Adapter(nativeAdapter.Get());
    wgpu::AdapterInfo props;
    adapter.GetInfo(&props);

    // NVIDIA等の独立GPUが見つかったらそれを採用
    if (props.adapterType == wgpu::AdapterType::DiscreteGPU) {
      selectedAdapter = adapter;
      found = true;
      std::cout << "Selected Adapter: " << std::string_view(props.device) << " (Discrete GPU)"
                << std::endl;
      break;
    }
  }

  // DiscreteGPUが見つからなければ、リストの先頭(Integrated GPU等)をフォールバックとして使う
  if (!found && !nativeAdapters.empty()) {
    selectedAdapter = wgpu::Adapter(nativeAdapters[0].Get());
    wgpu::AdapterInfo props;
    selectedAdapter.GetInfo(&props);
    std::cout << "Selected Adapter (Fallback): " << std::string_view(props.device) << std::endl;
  }

  if (!selectedAdapter) {
    std::cerr << "No suitable WebGPU adapter found." << std::endl;
    return -1;
  }

  // デバイスの作成
  wgpu::Device device = selectedAdapter.CreateDevice();

  // --- これ以降は元のコードと同じ ---

  // 4. 最適なフォーマットの取得
  wgpu::SurfaceCapabilities capabilities;
  surface.GetCapabilities(selectedAdapter, &capabilities);
  wgpu::TextureFormat preferredFormat = capabilities.formats[0];
  std::cout << "Selected Surface Format: " << (int)preferredFormat << std::endl;

  // Surface の構成
  wgpu::SurfaceConfiguration config = {};
  config.device = device;
  config.format = preferredFormat;
  config.usage = wgpu::TextureUsage::RenderAttachment;

  int width, height;
  glfwGetFramebufferSize(window, &width, &height);
  config.width = (width > 0) ? width : 800;
  config.height = (height > 0) ? height : 600;

  config.presentMode = wgpu::PresentMode::Fifo;
  config.alphaMode = wgpu::CompositeAlphaMode::Opaque;

  surface.Configure(&config);

  // シェーダーの作成
  wgpu::ShaderSourceWGSL wgslDesc;
  wgslDesc.code = shaderCode;
  wgpu::ShaderModuleDescriptor shaderModuleDesc;
  shaderModuleDesc.nextInChain = &wgslDesc;
  wgpu::ShaderModule shaderModule = device.CreateShaderModule(&shaderModuleDesc);

  // パイプラインの作成
  wgpu::ColorTargetState colorTarget = {};
  colorTarget.format = preferredFormat;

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

  wgpu::RenderPipeline pipeline = device.CreateRenderPipeline(&pipelineDesc);

  // メインループ
  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    wgpu::SurfaceTexture surfaceTexture;
    surface.GetCurrentTexture(&surfaceTexture);

    // ウィンドウ最小化時などの対策
    if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal) {
      continue;
    }

    wgpu::TextureView backbufferView = surfaceTexture.texture.CreateView();

    wgpu::CommandEncoder encoder = device.CreateCommandEncoder();

    wgpu::RenderPassColorAttachment colorAttachment;
    colorAttachment.view = backbufferView;
    colorAttachment.loadOp = wgpu::LoadOp::Clear;
    colorAttachment.storeOp = wgpu::StoreOp::Store;
    colorAttachment.clearValue = {0.1, 0.2, 0.3, 1.0};

    wgpu::RenderPassDescriptor renderPassDesc;
    renderPassDesc.colorAttachmentCount = 1;
    renderPassDesc.colorAttachments = &colorAttachment;

    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&renderPassDesc);
    pass.SetPipeline(pipeline);
    pass.Draw(3);
    pass.End();

    wgpu::CommandBuffer commands = encoder.Finish();
    device.GetQueue().Submit(1, &commands);
    surface.Present();
  }

  glfwTerminate();
  return 0;
}