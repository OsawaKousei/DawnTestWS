#pragma once

#include <GLFW/glfw3.h>
#include <dawn/dawn_proc.h>
#include <dawn/native/DawnNative.h>
#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <webgpu/webgpu_cpp.h>

class GraphicsService {
public:
  static auto create(GLFWwindow *window)
      -> tl::expected<std::unique_ptr<GraphicsService>, std::string>;

  auto render() -> void;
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
