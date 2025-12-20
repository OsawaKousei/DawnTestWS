#pragma once

#include <memory>
#include <string>
#include <tl/expected.hpp>

/**
 * @brief GLFW ライブラリのライフサイクルを管理する RAII ラッパー
 *
 * このクラスのインスタンスが存在する間、GLFW ライブラリは初期化された状態を維持します。
 * インスタンスが破棄されると、自動的に glfwTerminate() が呼び出されます。
 */
class GlfwContext {
public:
  /**
   * @brief GLFW を初期化し、コンテキストを作成します
   *
   * glfwInit() を呼び出し、成功した場合は GlfwContext のインスタンスを返します。
   * 失敗した場合はエラーメッセージを含む tl::unexpected を返します。
   *
   * @return 成功した場合は GlfwContext のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create() -> tl::expected<std::unique_ptr<GlfwContext>, std::string>;

  ~GlfwContext();

  // コピーと移動を禁止（GLFWの初期化状態はグローバルで一意であるため）
  GlfwContext(const GlfwContext &) = delete;
  auto operator=(const GlfwContext &) -> GlfwContext & = delete;
  GlfwContext(GlfwContext &&) = delete;
  auto operator=(GlfwContext &&) -> GlfwContext & = delete;

private:
  // std::make_unique で private コンストラクタを呼び出すためのアクセスキー
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  /**
   * @brief コンストラクタ（内部使用のみ）
   */
  explicit GlfwContext(PrivateKey key);
};
