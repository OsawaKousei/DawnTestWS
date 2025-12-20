#pragma once

#include "window_config.hpp"
#include <memory>
#include <string>
#include <tl/expected.hpp>

class ApplicationService {
public:
  /**
   * @brief ApplicationService のインスタンスを作成します
   *
   * @param config ウィンドウ設定
   * @return 成功した場合は ApplicationService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(const WindowConfig &config)
      -> tl::expected<std::unique_ptr<ApplicationService>, std::string>;

  ~ApplicationService();

  /**
   * @brief メインループを実行します
   */
  auto run() -> void;

private:
  ApplicationService();
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
