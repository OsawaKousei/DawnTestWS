#!/bin/bash
# scripts/build_dawn.sh
# Dawnを個別にビルド・インストールするスクリプト

set -e

PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE_NAME="cpp-simple-builder"
DAWN_INSTALL_DIR="${PROJECT_ROOT}/build/dawn_install"

# Dockerイメージのビルド（念のため）
docker build -t ${IMAGE_NAME} "${PROJECT_ROOT}/docker"

echo "=== Building and Installing Dawn ==="
echo "Install Directory: ${DAWN_INSTALL_DIR}"

# コンテナ内でビルドを実行
# 注意: Dawnのビルドオプションは CMakeLists.txt で指定していたものと合わせる必要があります
docker run --rm \
    --user $(id -u):$(id -g) \
    -v "${PROJECT_ROOT}:/workspace" \
    ${IMAGE_NAME} \
    bash -c "
        cmake -S external/dawn -B build/dawn_build \
            -DCMAKE_INSTALL_PREFIX=/workspace/build/dawn_install \
            -DCMAKE_BUILD_TYPE=Debug \
            -DDAWN_FETCH_DEPENDENCIES=ON \
            -DDAWN_ENABLE_INSTALL=ON \
            -DDAWN_WERROR=OFF \
            -DTINT_CHECK_FOR_WERROR=OFF \
            -DDAWN_BUILD_SAMPLES=OFF \
            -DDAWN_BUILD_EXAMPLES=OFF \
            -DDAWN_BUILD_TESTS=OFF \
            -DTINT_BUILD_TESTS=OFF \
            -DTINT_BUILD_SAMPLES=OFF \
            -DTINT_BUILD_DOCS=OFF \
            -DDAWN_ENABLE_BACKEND_VULKAN=ON \
            -DBUILD_SHARED_LIBS=OFF && \
        cmake --build build/dawn_build -j$(nproc) && \
        cmake --install build/dawn_build
    "

echo "=== Dawn Build Complete ==="
