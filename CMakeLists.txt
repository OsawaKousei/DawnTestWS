cmake_minimum_required(VERSION 3.22)
project(DawnStaticBuild CXX)

# --- 1. C++ 標準設定 ---
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

# --- 2. Dawn のビルドオプション設定 (add_subdirectory の前に記述) ---
# スタティックライブラリとしてビルド
set(BUILD_SHARED_LIBS OFF)

# 依存関係を CMake で自動取得 (depot_tools 不要)
set(DAWN_FETCH_DEPENDENCIES ON)

# 不要なビルド項目を無効化して高速化
set(DAWN_BUILD_MONOLITHIC_LIBRARY OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_INSTALL ON CACHE BOOL "" FORCE)
set(TINT_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)

# バックエンドの指定 (Linux 用に Vulkan を有効化)
set(DAWN_ENABLE_BACKEND_VULKAN ON CACHE BOOL "" FORCE)

# 【重要】警告をエラーとして扱わない設定（GCCでのビルド失敗を防ぐ）
set(DAWN_WERROR OFF CACHE BOOL "" FORCE)
set(TINT_CHECK_FOR_WERROR OFF CACHE BOOL "" FORCE)

# スタティックビルドの設定
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(DAWN_FETCH_DEPENDENCIES ON CACHE BOOL "" FORCE)

# --- 3. Dawn ソースの取り込み ---
set(DAWN_SOURCE_DIR "${CMAKE_SOURCE_DIR}/external/dawn")

if(NOT EXISTS "${DAWN_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Dawn source not found at ${DAWN_SOURCE_DIR}. Please run init.sh first.")
endif()

set(VulkanHeaders_DIR "${DAWN_SOURCE_DIR}/third_party/vulkan-headers/src")

# Dawn の CMake プロジェクトを追加
# 第二引数はビルド中間ファイルの出力先ディレクトリ
add_subdirectory(${DAWN_SOURCE_DIR} "${CMAKE_BINARY_DIR}/dawn_build")

# --- 4. 検証用実行ファイルの定義 ---
# ここでは最小限の初期化コードを確認するための実行ファイルを作成します
add_executable(dawn_check src/main.cpp)

# --- 5. インクルードパスの設定 ---
target_include_directories(dawn_check PRIVATE
    ${DAWN_SOURCE_DIR}/include
    "${CMAKE_BINARY_DIR}/dawn_build/gen/include"
)

# --- 6. ライブラリのリンク ---
# Dawn の CMake はエイリアス (dawn::...) を提供しています
target_link_libraries(dawn_check
    PRIVATE
    dawn_native
    dawn_proc
    webgpu_cpp
    Threads::Threads
    ZLIB::ZLIB
    ${CMAKE_DL_LIBS}
)

# --- 7. コンパイルコマンドの書き出し (LSP/補完用) ---
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)