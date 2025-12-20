#include "application_service.hpp"
#include "window_config.hpp"
#include <fmt/core.h>

auto main() -> int {
  const WindowConfig windowConfig = {.width = 800, .height = 600, .title = "Dawn WebGPU Triangle"};

  auto appService = ApplicationService::create(windowConfig);
  if (!appService) {
    fmt::print(stderr, "Error: {}\n", appService.error());
    return -1;
  }

  (*appService)->run();

  return 0;
}
