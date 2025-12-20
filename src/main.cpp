#include <dawn/native/DawnNative.h>
#include <fmt/core.h>
#include <webgpu/webgpu_cpp.h>

auto main() -> int {
  // Dawnのネイティブインスタンスを作成
  auto instance = std::make_unique<dawn::native::Instance>();

  fmt::print("Dawn static library build check: SUCCESS\n");
  fmt::print("WebGPU instance created at: {}\n", fmt::ptr(instance.get()));

  return 0;
}
