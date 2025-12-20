cmake_minimum_required(VERSION 3.22)
project(DawnStaticBuild CXX)

# --- 1. 開発支援設定 ---
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- 2. C++ 標準・ビルド基本設定 ---
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# スタティックライブラリを他で再利用しやすくするため、-fPIC を付与
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# --- 依存関係の定義 ---
include(FetchContent)

# 1. tl::expected
set(EXPECTED_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  expected
  GIT_REPOSITORY https://github.com/TartanLlama/expected.git
  GIT_TAG        v1.3.1
)
FetchContent_MakeAvailable(expected)

# 2. fmt
FetchContent_Declare(
  fmt
  GIT_REPOSITORY https://github.com/fmtlib/fmt.git
  GIT_TAG        12.1.0
)
FetchContent_MakeAvailable(fmt)

# --- 3. Dawn ビルドオプション (add_subdirectory 前に CACHE で設定) ---
# 基本戦略: 必要なもの以外すべて OFF にしてビルド速度と安定性を優先
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(DAWN_FETCH_DEPENDENCIES ON CACHE BOOL "" FORCE)
set(DAWN_WERROR OFF CACHE BOOL "" FORCE)
set(TINT_CHECK_FOR_WERROR OFF CACHE BOOL "" FORCE)

# ビルド項目の削減
set(DAWN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_INSTALL ON CACHE BOOL "" FORCE)

# バックエンドの最適化 (Vulkanのみに絞り、他を明示的にオフ)
set(DAWN_ENABLE_BACKEND_VULKAN ON CACHE BOOL "" FORCE)
set(DAWN_ENABLE_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_BACKEND_D3D11 OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_BACKEND_D3D12 OFF CACHE BOOL "" FORCE)
set(DAWN_ENABLE_BACKEND_METAL OFF CACHE BOOL "" FORCE)

# --- 4. Dawn ソースの取り込み ---
set(DAWN_SOURCE_DIR "${CMAKE_SOURCE_DIR}/external/dawn")
if(NOT EXISTS "${DAWN_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Dawn source not found. Please run your init/fetch script.")
endif()

# Dawn プロジェクトの追加
add_subdirectory(${DAWN_SOURCE_DIR} "${CMAKE_BINARY_DIR}/dawn_build")

# --- 5. 実行ファイルの定義 ---
# ホストのシステムライブラリ（GLFW, X11, Vulkan）を検索
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW REQUIRED glfw3)
pkg_check_modules(X11 REQUIRED x11)

add_executable(DawnTriangle src/main.cpp)

# マクロ定義（GLFWのネイティブアクセス用）
target_compile_definitions(DawnTriangle PRIVATE GLFW_EXPOSE_NATIVE_X11)

# --- 6. コンパイルオプション ---
# Sanitizer のオプション化
option(ENABLE_SANITIZER "Enable address and undefined sanitizer" ON)

target_compile_options(DawnTriangle PRIVATE 
    -Wall -Wextra -Werror 
    -fno-omit-frame-pointer
)

if(ENABLE_SANITIZER)
    target_compile_options(DawnTriangle PRIVATE -fsanitize=address,undefined)
    target_link_options(DawnTriangle PRIVATE -fsanitize=address,undefined)
endif()

# --- 7. インクルードパスの設定 ---
# Dawn が生成するヘッダー (webgpu.h 等) は build/gen/include にあるため、
# ターゲット dawn_headers からパスを引き継ぐのが最も安全です。
target_include_directories(DawnTriangle PRIVATE
    ${DAWN_SOURCE_DIR}/include
    ${GLFW_INCLUDE_DIRS}
    ${X11_INCLUDE_DIRS}
)

# --- 8. ライブラリのリンク ---
# dawn_native: WebGPUの実装本体
# dawn_proc:   webgpu.h の関数ポインタを管理するプロシージャ
# webgpu_cpp:  WebGPUの C++ ラッパー (wgpu::XXX)
target_link_libraries(DawnTriangle
    PRIVATE
    dawn_native
    dawn_proc
    webgpu_cpp
    ${GLFW_LIBRARIES}
    ${X11_LIBRARIES}
)
