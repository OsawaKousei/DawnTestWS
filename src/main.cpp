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
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  // X11 の 32bit Visual を強制するために Alpha チャンネルを要求する
  // glfwWindowHint(GLFW_RED_BITS, 8);
  // glfwWindowHint(GLFW_GREEN_BITS, 8);
  // glfwWindowHint(GLFW_BLUE_BITS, 8);
  // glfwWindowHint(GLFW_ALPHA_BITS, 8);
  // 透明度を許可することで 32bit Visual が選ばれやすくなる
  glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

  GLFWwindow *window = glfwCreateWindow(800, 600, "Dawn WebGPU Triangle", nullptr, nullptr);

  DawnProcTable procs = dawn::native::GetProcs();
  dawnProcSetProcs(&procs);

  auto nativeInstance = std::make_unique<dawn::native::Instance>();
  wgpu::RequestAdapterOptions options = {};
  auto adapters = nativeInstance->EnumerateAdapters(&options);
  wgpu::Adapter adapter = wgpu::Adapter(adapters[0].Get());
  wgpu::Device device = wgpu::Device::Acquire(adapters[0].CreateDevice());

  // 1. Surfaceの作成
  wgpu::SurfaceSourceXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(window);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  wgpu::Surface surface = wgpu::Instance(nativeInstance->Get()).CreateSurface(&surfaceDesc);

  // 【重要】2. ウィンドウを強制的に表示し、Xサーバに認識させる
  glfwShowWindow(window);
  glfwPollEvents(); // X11のイベントキューを処理してウィンドウを「マップ」させる

  // 2. 最適なフォーマットの取得 (X11 BadMatch 対策)
  wgpu::SurfaceCapabilities capabilities;
  surface.GetCapabilities(adapter, &capabilities);
  wgpu::TextureFormat preferredFormat = capabilities.formats[0];
  std::cout << "Selected Surface Format: " << (int)preferredFormat << std::endl;

  // 3. Surface の構成
  // Surface設定の初期化
  wgpu::SurfaceConfiguration config = {};
  config.device = device;
  config.format = preferredFormat;
  config.usage = wgpu::TextureUsage::RenderAttachment;

  // 初期サイズ設定
  // (とりあえず0にしておき、ループ内で正しいサイズを設定させる手もありますが、念のため取得)
  int width, height;
  glfwGetFramebufferSize(window, &width, &height);
  config.width = (width > 0) ? width : 800;
  config.height = (height > 0) ? height : 600;

  config.presentMode = wgpu::PresentMode::Fifo;
  config.alphaMode = wgpu::CompositeAlphaMode::Opaque;

  surface.Configure(&config);

  // 4. シェーダーの作成
  wgpu::ShaderSourceWGSL wgslDesc;
  wgslDesc.code = shaderCode;
  wgpu::ShaderModuleDescriptor shaderModuleDesc;
  shaderModuleDesc.nextInChain = &wgslDesc;
  wgpu::ShaderModule shaderModule = device.CreateShaderModule(&shaderModuleDesc);

  // 5. パイプラインの作成 (ここで preferredFormat を使用)
  wgpu::ColorTargetState colorTarget = {}; // 宣言はここ1回だけにする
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
  // 6. メインループ
  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    wgpu::SurfaceTexture surfaceTexture;
    surface.GetCurrentTexture(&surfaceTexture);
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