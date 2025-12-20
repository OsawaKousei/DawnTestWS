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

# --- 3. Dawn (Pre-built) ---
# scripts/build_dawn.sh でビルド・インストールされた Dawn を使用する
set(CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/dawn_install" ${CMAKE_PREFIX_PATH})
find_package(Dawn REQUIRED)

# --- 5. 実行ファイルの定義 ---
# ホストのシステムライブラリ（X11, Vulkan）を検索
# GLFWは静的リンクのためにソースからビルドする
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(X11 REQUIRED x11)

# GLFWの設定
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE) # Waylandサポートを無効化
add_subdirectory("${CMAKE_SOURCE_DIR}/external/dawn/third_party/glfw" "${CMAKE_BINARY_DIR}/glfw_build")

add_executable(DawnTriangle
    src/main.cpp
    src/glfw_wrapper.hpp
    src/glfw_wrapper.cpp
    src/window_config.hpp
    src/window_service.hpp
    src/window_service.cpp
    src/graphics_service.hpp
    src/graphics_service.cpp
    src/application_service.hpp
    src/application_service.cpp
)

# マクロ定義（GLFWのネイティブアクセス用）
target_compile_definitions(DawnTriangle PRIVATE GLFW_EXPOSE_NATIVE_X11)

# --- 7. インクルードパスの設定 ---
target_include_directories(DawnTriangle PRIVATE
    ${X11_INCLUDE_DIRS}
)

# --- 8. ライブラリのリンク ---
# dawn::webgpu_dawn: Dawnの全機能（Native, Proc, C++ Wrapper）を含む単一の静的ライブラリ
target_link_libraries(DawnTriangle
    PRIVATE
    dawn::webgpu_dawn
    fmt::fmt
    tl::expected
    glfw
    ${X11_LIBRARIES}
)
