#include <dawn/native/DawnNative.h>
#include <iostream>
#include <webgpu/webgpu_cpp.h>

auto main() -> int {
  // Dawnのネイティブインスタンスを作成
  auto instance = std::make_unique<dawn::native::Instance>();

  std::cout << "Dawn static library build check: SUCCESS" << std::endl;
  std::cout << "WebGPU instance created at: " << instance.get() << std::endl;

  return 0;
}