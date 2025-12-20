#pragma once
#include <string>

/**
 * @brief ウィンドウの設定を保持する構造体
 */
struct WindowConfig {
  /**
   * @brief ウィンドウの幅
   */
  const int width;

  /**
   * @brief ウィンドウの高さ
   */
  const int height;

  /**
   * @brief ウィンドウのタイトル
   */
  const std::string title;
};
