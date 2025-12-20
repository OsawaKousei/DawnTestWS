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
 * ウィンドウのライフサイクルを管理し、アプリケーションの他の部分から GLFW の詳細を隠蔽します。
 */
class WindowService {
public:
  /**
   * @brief WindowService のインスタンスを作成します
   *
   * 指定された設定に基づいて GLFW ウィンドウを作成します。
   *
   * @param config ウィンドウ設定（幅、高さ、タイトル）
   * @return 成功した場合は WindowService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(const WindowConfig &config)
      -> tl::expected<std::unique_ptr<WindowService>, std::string>;

  ~WindowService();

  // コピーと移動を禁止（ウィンドウリソースは一意であるため）
  WindowService(const WindowService &) = delete;
  auto operator=(const WindowService &) -> WindowService & = delete;
  WindowService(WindowService &&) = delete;
  auto operator=(WindowService &&) -> WindowService & = delete;

  /**
   * @brief 生の GLFWwindow ポインタを取得します
   *
   * WebGPU サーフェスの作成など、低レベルな操作が必要な場合に使用します。
   *
   * @return GLFWwindow ポインタ
   */
  [[nodiscard]] auto getWindow() const -> GLFWwindow *;

  /**
   * @brief ウィンドウが閉じられるべきかどうかを確認します
   *
   * ユーザーが閉じるボタンを押したか、Alt+F4 を押した場合などに true を返します。
   *
   * @return ウィンドウを閉じるべき場合は true
   */
  [[nodiscard]] auto shouldClose() const -> bool;

  /**
   * @brief 保留中のイベントを処理します
   *
   * キーボード入力、マウス移動、ウィンドウリサイズなどのイベントを処理し、
   * 関連するコールバックを呼び出します。
   */
  auto pollEvents() const -> void;

  /**
   * @brief 現在のフレームバッファサイズを取得します
   *
   * ピクセル単位のサイズを返します（HiDPI 環境ではウィンドウサイズと異なる場合があります）。
   *
   * @return 幅と高さのペア
   */
  [[nodiscard]] auto getFramebufferSize() const -> std::pair<int, int>;

private:
  // std::make_unique で private コンストラクタを呼び出すためのアクセスキー
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  /**
   * @brief コンストラクタ（内部使用のみ）
   */
  explicit WindowService(PrivateKey key, GLFWwindow *window);

private:
  UniqueWindow window_;
};
