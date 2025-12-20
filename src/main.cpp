#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <dawn/dawn_proc.h>
#include <dawn/native/DawnNative.h>
#include <iostream>
#include <vector>
#include <webgpu/webgpu_cpp.h>

// 最小限のWGSLシェーダー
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

auto main() -> int {
  // 1. GLFWの初期化
  if (!glfwInit())
    return -1;
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  GLFWwindow *window = glfwCreateWindow(800, 600, "Dawn WebGPU Triangle", nullptr, nullptr);

  // 2. Dawnの関数ポインタの設定
  DawnProcTable procs = dawn::native::GetProcs();
  dawnProcSetProcs(&procs);

  // 3. Instance / Adapter / Device の作成
  auto instance = std::make_unique<dawn::native::Instance>();
  instance->DiscoverDefaultAdapters();
  auto adapters = instance->GetAdapters();
  wgpu::Adapter adapter = wgpu::Adapter(adapters[0].Get());
  wgpu::Device device = wgpu::Device::Acquire(adapters[0].CreateDevice());

  // 4. Surfaceの作成 (Linux/X11)
  wgpu::SurfaceDescriptorFromXlibWindow xlibDesc;
  xlibDesc.display = glfwGetX11Display();
  xlibDesc.window = glfwGetX11Window(window);

  wgpu::SurfaceDescriptor surfaceDesc;
  surfaceDesc.nextInChain = &xlibDesc;
  wgpu::Surface surface = wgpu::Instance(instance->Get()).CreateSurface(&surfaceDesc);

  // 5. SwapChain (Surface Configuration)
  wgpu::SurfaceConfiguration config = {};
  config.device = device;
  config.format = wgpu::TextureFormat::BGRA8Unorm;
  config.width = 800;
  config.height = 600;
  config.presentMode = wgpu::PresentMode::Fifo;
  surface.Configure(&config);

  // 6. シェーダーとパイプラインの作成
  wgpu::ShaderModuleWGSLDescriptor wgslDesc;
  wgslDesc.code = shaderCode;
  wgpu::ShaderModuleDescriptor shaderModuleDesc;
  shaderModuleDesc.nextInChain = &wgslDesc;
  wgpu::ShaderModule shaderModule = device.CreateShaderModule(&shaderModuleDesc);

  wgpu::ColorTargetState colorTarget;
  colorTarget.format = wgpu::TextureFormat::BGRA8Unorm;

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

  // 7. メインループ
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