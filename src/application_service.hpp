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
   * 依存性の注入を行い、アプリケーションのメインロジックを管理するオブジェクトを生成します。
   * コンストラクタを直接呼び出すことはできず、このファクトリメソッドを使用する必要があります。
   *
   * @param windowService WindowService のインスタンス（所有権を移動）
   * @param graphicsService GraphicsService のインスタンス（所有権を移動）
   * @return 成功した場合は ApplicationService のユニークポインタ、失敗した場合はエラーメッセージ
   */
  static auto create(std::unique_ptr<WindowService> windowService,
                     std::unique_ptr<GraphicsService> graphicsService)
      -> std::unique_ptr<ApplicationService>;

  ~ApplicationService();

  // コピーと移動を禁止（一意なサービスオブジェクトであるため）
  ApplicationService(const ApplicationService &) = delete;
  auto operator=(const ApplicationService &) -> ApplicationService & = delete;
  ApplicationService(ApplicationService &&) = delete;
  auto operator=(ApplicationService &&) -> ApplicationService & = delete;

  /**
   * @brief アプリケーションのメインループを実行します
   *
   * ウィンドウが閉じられるまで、イベント処理、状態更新、レンダリングを繰り返します。
   * このメソッドはブロッキングであり、アプリケーションが終了するまで戻りません。
   */
  auto run() -> void;

private:
  // std::make_unique で private コンストラクタを呼び出すためのアクセスキー
  struct PrivateKey {
    explicit PrivateKey() = default;
  };

public:
  /**
   * @brief コンストラクタ（内部使用のみ）
   *
   * PrivateKey を要求することで、外部からの直接インスタンス化を禁止しています。
   */
  explicit ApplicationService(PrivateKey key, std::unique_ptr<WindowService> windowService,
                              std::unique_ptr<GraphicsService> graphicsService);

private:
  // Pimpl イディオムを使用して実装詳細を隠蔽
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
