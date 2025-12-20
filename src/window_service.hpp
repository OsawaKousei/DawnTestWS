#pragma once

#include "window_config.hpp"
#include <GLFW/glfw3.h>
#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <utility>

// Custom Deleter for GLFWwindow
/**
 * @brief GLFWwindow のためのカスタムデリータ
 */
struct WindowDeleter {
  void operator()(GLFWwindow *ptr) const;
};
using UniqueWindow = std::unique_ptr<GLFWwindow, WindowDeleter>;

/**
 * @brief ウィンドウ管理サービス
 *
 * GLFWウィンドウの作成、管理、イベントポーリングなどを担当します。
 */
class WindowService {
public:
  /**
   * @brief WindowService のインスタンスを作成します
   *
   * @param config ウィンドウ設定
   * @return 成功した場合は WindowService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(const WindowConfig &config)
      -> tl::expected<std::unique_ptr<WindowService>, std::string>;

  ~WindowService();

  WindowService(const WindowService &) = delete;
  auto operator=(const WindowService &) -> WindowService & = delete;
  WindowService(WindowService &&) = delete;
  auto operator=(WindowService &&) -> WindowService & = delete;

  /**
   * @brief 生の GLFWwindow ポインタを取得します
   *
   * @return GLFWwindow ポインタ
   */
  [[nodiscard]] auto getWindow() const -> GLFWwindow *;

  /**
   * @brief ウィンドウが閉じられるべきかどうかを確認します
   *
   * @return 閉じられるべき場合は true、そうでない場合は false
   */
  [[nodiscard]] auto shouldClose() const -> bool;

  /**
   * @brief イベントをポーリングします
   */
  auto pollEvents() const -> void;

  /**
   * @brief フレームバッファのサイズを取得します
   *
   * @return 幅と高さのペア
   */
  [[nodiscard]] auto getFramebufferSize() const -> std::pair<int, int>;

private:
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  explicit WindowService(PrivateKey key, GLFWwindow *window);

private:
  UniqueWindow window_;
};
