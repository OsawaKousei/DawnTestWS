#pragma once

#include "window_config.hpp"
#include <memory>
#include <string>
#include <tl/expected.hpp>

class WindowService;
class GraphicsService;

class ApplicationService {
public:
  /**
   * @brief ApplicationService のインスタンスを作成します
   *
   * @param windowService WindowService のインスタンス
   * @param graphicsService GraphicsService のインスタンス
   * @return 成功した場合は ApplicationService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(std::unique_ptr<WindowService> windowService,
                     std::unique_ptr<GraphicsService> graphicsService)
      -> std::unique_ptr<ApplicationService>;

  ~ApplicationService();

  ApplicationService(const ApplicationService &) = delete;
  auto operator=(const ApplicationService &) -> ApplicationService & = delete;
  ApplicationService(ApplicationService &&) = delete;
  auto operator=(ApplicationService &&) -> ApplicationService & = delete;

  /**
   * @brief メインループを実行します
   */
  auto run() -> void;

private:
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  explicit ApplicationService(PrivateKey key, std::unique_ptr<WindowService> windowService,
                              std::unique_ptr<GraphicsService> graphicsService);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
