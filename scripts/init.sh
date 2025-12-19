#!/bin/bash
set -e

# プロジェクトのルートディレクトリを特定
PROJECT_ROOT=$(cd "$(dirname "$0")/.." && pwd)
EXTERNAL_DIR="$PROJECT_ROOT/external"
DAWN_DIR="$EXTERNAL_DIR/dawn"

echo "--- Initializing Project Environment ---"

# 1. 必要なディレクトリの作成
mkdir -p "$EXTERNAL_DIR"
mkdir -p "$PROJECT_ROOT/build"

# 2. Google Dawn ソースコードの取得
if [ ! -d "$DAWN_DIR/.git" ]; then
    echo "Cloning Google Dawn repository..."
    # --depth 1 を付けると履歴を限定して高速化できますが、
    # 特定のコミットに切り替える可能性がある場合は通常クローンを推奨します。
    git clone https://dawn.googlesource.com/dawn "$DAWN_DIR"
else
    echo "Google Dawn repository already exists. Skipping clone."
    # 必要に応じて最新の状態に更新する場合
    # cd "$DAWN_DIR" && git pull && cd -
fi

# 3. Dawn内部の依存関係について
# DawnはCMakeのビルド時に DAWN_FETCH_DEPENDENCIES=ON を指定することで
# 必要なライブラリ(Tint, Abseil, etc.)を自動取得します。
# ここではレポジトリ本体の準備のみ行います。

echo "--- Initialization Complete ---"
echo "Directory structure created:"
echo "  - external/dawn       (Source code)"
echo "  - build/              (Build artifacts)"
echo ""
echo "Next step: Run ./scripts/build.sh to start the containerized build."