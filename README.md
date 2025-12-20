# Dawn WebGPU Triangle

このプロジェクトは、Google の WebGPU 実装である [Dawn](https://dawn.googlesource.com/dawn) を使用して、C++ で三角形を描画するサンプルアプリケーションです。
ウィンドウ管理には GLFW を使用し、ビルドシステムには CMake を採用しています。また、再現性の高いビルド環境を提供するために Docker を利用しています。

## 特徴

- **C++20**: 最新の C++ 標準を使用。
- **WebGPU (Dawn)**: 次世代グラフィックス API である WebGPU のネイティブ実装を使用。
- **GLFW**: クロスプラットフォームなウィンドウ管理。
- **Docker ビルド**: ホスト環境を汚さず、一貫したビルド環境を提供。
- **静的リンク**: 依存関係を静的にリンクし、ポータビリティを向上。

## 必要要件

- **Docker**: ビルド環境として使用します。
- **Git**: ソースコードの取得に使用します。
- **X11 サーバー** (Linux の場合): GUI アプリケーションを表示するために必要です。

## セットアップとビルド

このプロジェクトは、スクリプトを使用してセットアップとビルドを簡略化しています。
ビルドプロセスは、依存ライブラリ（Dawn）のビルドと、アプリケーション本体のビルドの 2 段階に分かれています。

### 1. 初期化

まず、必要な依存関係（Dawn など）をダウンロードするために初期化スクリプトを実行します。

```bash
./scripts/init.sh
```

このスクリプトは `external/dawn` に Google Dawn のリポジトリをクローンします。

### 2. ビルド

Docker コンテナを使用してプロジェクトをビルドします。

```bash
./scripts/build.sh
```

このスクリプトは以下の処理を行います：

1.  `docker/Dockerfile` からビルド用イメージを作成します。
2.  **Dawn のビルド**: `build/dawn_install` に Dawn がインストールされていない場合、自動的に `scripts/build_dawn.sh` を実行して Dawn をビルド・インストールします（初回は時間がかかります）。
3.  **アプリケーションのビルド**: コンテナ内で CMake を実行し、Dawn をリンクしてアプリケーションをビルドします。
4.  生成された実行ファイルは `build/DawnTriangle` に配置されます。

※ Dawn のみを再ビルドしたい場合は、`./scripts/build_dawn.sh` を直接実行することも可能です。

## 実行方法

ビルドが成功したら、生成された実行ファイルを実行します。

```bash
./build/DawnTriangle
```

成功すると、ウィンドウが表示され、三角形が描画されます。

## プロジェクト構成

```
.
├── CMakeLists.txt          # CMake ビルド定義
├── build/                  # ビルド成果物（自動生成）
├── docker/                 # Docker ビルド環境設定
│   └── Dockerfile
├── docs/                   # ドキュメント
│   ├── BuildStrategy.md    # ビルド戦略の詳細
│   ├── CodingGuideline.md  # コーディング規約
│   └── TestingStrategy.md  # テスト戦略
├── external/               # 外部依存関係（Dawnなど）
├── scripts/                # ユーティリティスクリプト
│   ├── build.sh            # ビルド実行スクリプト
│   └── init.sh             # 初期化スクリプト
└── src/                    # ソースコード
    ├── main.cpp            # エントリーポイント（依存関係の構築と注入）
    ├── application_service.* # アプリケーション全体の制御
    ├── glfw_wrapper.*      # GLFW ライブラリの RAII ラッパー
    ├── graphics_service.*  # WebGPU レンダリングロジック
    ├── window_service.*    # GLFW ウィンドウ管理
    └── window_config.hpp   # ウィンドウ設定
```

## 技術スタック

- **言語**: C++20
- **ビルドシステム**: CMake
- **グラフィックス API**: WebGPU (Dawn)
- **ウィンドウ管理**: GLFW
- **ユーティリティ**:
  - [fmt](https://github.com/fmtlib/fmt): 文字列フォーマット
  - [tl::expected](https://github.com/TartanLlama/expected): エラーハンドリング
