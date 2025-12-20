// clang-format off
#include <dawn/dawn_proc.h>
#include <dawn/native/DawnNative.h>
#include <webgpu/webgpu_cpp.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <fmt/core.h>
#include <tl/expected.hpp>

#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <ranges>
#include <algorithm>
#include <span>
// clang-format on

namespace {

constexpr std::string_view kShaderCode = R"(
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

// 1. Data Object
struct WindowConfig {
  const int width;
  const int height;
  const std::string title;
};

// Custom Deleter for GLFWwindow
struct WindowDeleter {
  void operator()(GLFWwindow *ptr) const {
    if (ptr)
      glfwDestroyWindow(ptr);
  }
};
using UniqueWindow = std::unique_ptr<GLFWwindow, WindowDeleter>;

} // namespace

// 2. Service Object: Window Management
class WindowService {
public:
  static tl::expected<std::unique_ptr<WindowService>, std::string>
  create(const WindowConfig &config) {
    if (!glfwInit()) {
      return tl::make_unexpected("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

    GLFWwindow *rawWindow =
        glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
    if (!rawWindow) {
      glfwTerminate();
      return tl::make_unexpected("Failed to create GLFW window");
    }

    return std::unique_ptr<WindowService>(new WindowService(rawWindow));
  }

  ~WindowService() {
    window_.reset(); // Destroy window first
    glfwTerminate();
  }

  GLFWwindow *getWindow() const { return window_.get(); }

  bool shouldClose() const { return glfwWindowShouldClose(window_.get()); }
  void pollEvents() const { glfwPollEvents(); }

  std::pair<int, int> getFramebufferSize() const {
    int width, height;
    glfwGetFramebufferSize(window_.get(), &width, &height);
    return {width, height};
  }

private:
  explicit WindowService(GLFWwindow *window) : window_(window) {}
  UniqueWindow window_;
};

// 3. Service Object: Graphics Management
class GraphicsService {
public:
  static tl::expected<std::unique_ptr<GraphicsService>, std::string> create(GLFWwindow *window) {
    // Use new to access private constructor
    auto service = std::unique_ptr<GraphicsService>(new GraphicsService());
    auto result = service->initialize(window);
    if (!result) {
      return tl::make_unexpected(result.error());
    }
    return service;
  }

  void render() {
    wgpu::SurfaceTexture surfaceTexture;
    surface_.GetCurrentTexture(&surfaceTexture);

    if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal) {
      return;
    }

    wgpu::TextureView backbufferView = surfaceTexture.texture.CreateView();
    wgpu::CommandEncoder encoder = device_.CreateCommandEncoder();

    wgpu::RenderPassColorAttachment colorAttachment;
    colorAttachment.view = backbufferView;
    colorAttachment.loadOp = wgpu::LoadOp::Clear;
    colorAttachment.storeOp = wgpu::StoreOp::Store;
    colorAttachment.clearValue = {0.1, 0.2, 0.3, 1.0};

    wgpu::RenderPassDescriptor renderPassDesc;
    renderPassDesc.colorAttachmentCount = 1;
    renderPassDesc.colorAttachments = &colorAttachment;

    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&renderPassDesc);
    pass.SetPipeline(pipeline_);
    pass.Draw(3);
    pass.End();

    wgpu::CommandBuffer commands = encoder.Finish();
    device_.GetQueue().Submit(1, &commands);
    surface_.Present();
  }

  void resize(int width, int height) {
    if (width <= 0 || height <= 0)
      return;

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

private:
  GraphicsService() = default;

  tl::expected<void, std::string> initialize(GLFWwindow *window) {
    // Dawn Init
    procs_ = dawn::native::GetProcs();
    dawnProcSetProcs(&procs_);
    nativeInstance_ = std::make_unique<dawn::native::Instance>();
    instance_ = wgpu::Instance(nativeInstance_->Get());

    // Surface Creation
    wgpu::SurfaceSourceXlibWindow xlibDesc;
    xlibDesc.display = glfwGetX11Display();
    xlibDesc.window = glfwGetX11Window(window);

    wgpu::SurfaceDescriptor surfaceDesc;
    surfaceDesc.nextInChain = &xlibDesc;
    surface_ = instance_.CreateSurface(&surfaceDesc);

    // Adapter Selection
    wgpu::RequestAdapterOptions options = {};
    options.compatibleSurface = surface_;

    auto nativeAdapters = nativeInstance_->EnumerateAdapters(&options);

    // Use std::ranges to find DiscreteGPU
    auto it = std::ranges::find_if(nativeAdapters, [](const auto &nativeAdapter) {
      wgpu::Adapter adapter(nativeAdapter.Get());
      wgpu::AdapterInfo info;
      adapter.GetInfo(&info);
      return info.adapterType == wgpu::AdapterType::DiscreteGPU;
    });

    wgpu::Adapter selectedAdapter;
    if (it != nativeAdapters.end()) {
      selectedAdapter = wgpu::Adapter(it->Get());
      wgpu::AdapterInfo info;
      selectedAdapter.GetInfo(&info);
      fmt::print("Selected Adapter: {} (Discrete GPU)\n", std::string_view(info.device));
    } else if (!nativeAdapters.empty()) {
      selectedAdapter = wgpu::Adapter(nativeAdapters[0].Get());
      wgpu::AdapterInfo info;
      selectedAdapter.GetInfo(&info);
      fmt::print("Selected Adapter (Fallback): {}\n", std::string_view(info.device));
    } else {
      return tl::make_unexpected("No suitable WebGPU adapter found.");
    }

    device_ = selectedAdapter.CreateDevice();

    // Surface Configuration
    wgpu::SurfaceCapabilities capabilities;
    surface_.GetCapabilities(selectedAdapter, &capabilities);
    preferredFormat_ = capabilities.formats[0];
    fmt::print("Selected Surface Format: {}\n", (int)preferredFormat_);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    resize(width, height);

    // Pipeline Creation
    return createPipeline();
  }

  tl::expected<void, std::string> createPipeline() {
    wgpu::ShaderSourceWGSL wgslDesc;
    wgslDesc.code = kShaderCode.data();
    wgpu::ShaderModuleDescriptor shaderModuleDesc;
    shaderModuleDesc.nextInChain = &wgslDesc;
    wgpu::ShaderModule shaderModule = device_.CreateShaderModule(&shaderModuleDesc);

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

  DawnProcTable procs_;
  std::unique_ptr<dawn::native::Instance> nativeInstance_;
  wgpu::Instance instance_;
  wgpu::Surface surface_;
  wgpu::Device device_;
  wgpu::RenderPipeline pipeline_;
  wgpu::TextureFormat preferredFormat_;
};

int main() {
  const WindowConfig windowConfig{800, 600, "Dawn WebGPU Triangle"};

  auto windowService = WindowService::create(windowConfig);
  if (!windowService) {
    fmt::print(stderr, "Error: {}\n", windowService.error());
    return -1;
  }

  // Map window before adapter selection (as per original logic)
  (*windowService)->pollEvents();

  auto graphicsService = GraphicsService::create((*windowService)->getWindow());
  if (!graphicsService) {
    fmt::print(stderr, "Error: {}\n", graphicsService.error());
    return -1;
  }

  while (!(*windowService)->shouldClose()) {
    (*windowService)->pollEvents();
    (*graphicsService)->render();
  }

  return 0;
}
