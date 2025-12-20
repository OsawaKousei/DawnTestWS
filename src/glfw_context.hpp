#pragma once

#include <memory>
#include <string>
#include <tl/expected.hpp>

/**
 * @brief GLFW ライブラリのライフサイクルを管理する RAII ラッパー
 */
class GlfwContext {
public:
  /**
   * @brief GLFW を初期化し、コンテキストを作成します
   *
   * @return 成功した場合は GlfwContext のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create() -> tl::expected<std::unique_ptr<GlfwContext>, std::string>;

  ~GlfwContext();

  GlfwContext(const GlfwContext &) = delete;
  auto operator=(const GlfwContext &) -> GlfwContext & = delete;
  GlfwContext(GlfwContext &&) = delete;
  auto operator=(GlfwContext &&) -> GlfwContext & = delete;

private:
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  explicit GlfwContext(PrivateKey key);
};
