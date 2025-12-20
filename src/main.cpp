#include "graphics_service.hpp"
#include "window_config.hpp"
#include "window_service.hpp"
#include <fmt/core.h>

auto main() -> int {
  const WindowConfig windowConfig = {.width = 800, .height = 600, .title = "Dawn WebGPU Triangle"};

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
