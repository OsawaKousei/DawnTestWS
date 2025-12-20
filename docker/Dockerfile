FROM ubuntu:22.04

# インタラクティブな入力を無効化
ENV DEBIAN_FRONTEND=noninteractive

# 1. 基本ツールとGCC 12、依存ライブラリのインストール
# pkg-config, x11, vulkan関連のヘッダーはDawnのビルドに必須です
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    gcc-12 \
    g++-12 \
    git \
    ca-certificates \
    curl \
    unzip \
    && rm -rf /var/lib/apt/lists/*

# 2. Go 1.23+ のインストール (Ubuntu標準は古いためバイナリから)
RUN curl -OL https://go.dev/dl/go1.25.5.linux-amd64.tar.gz && \
    tar -C /usr/local -xzf go1.25.5.linux-amd64.tar.gz && \
    rm go1.25.5.linux-amd64.tar.gz

# 3. Ninja 1.12 のインストール (Ubuntu標準 1.10 は要件を満たさないため)
RUN curl -L https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-linux.zip -o ninja.zip && \
    unzip ninja.zip && \
    mv ninja /usr/local/bin/ && \
    rm ninja.zip

# 4. depot_tools のインストール
RUN git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git /opt/depot_tools

# 追加の依存ライブラリのインストール
RUN apt-get update && apt-get install -y --no-install-recommends \
    python3 \
    python3-pip \
    pkg-config \
    libxrandr-dev \ 
    libxinerama-dev \
    libxcursor-dev \
    mesa-common-dev \
    libx11-xcb-dev \
    nodejs \
    npm \
    && rm -rf /var/lib/apt/lists/*

RUN apt-get update && apt-get install -y --no-install-recommends \
    zlib1g-dev \
    libxi-dev \
    libglfw3-dev \
    && rm -rf /var/lib/apt/lists/*

# 5. 環境変数の設定
# depot_tools と Go を PATH に追加
ENV PATH="/opt/depot_tools:/usr/local/go/bin:${PATH}" \
    CC=gcc-12 \
    CXX=g++-12 \
    CXXFLAGS="-std=c++20" \
    # depot_toolsがPythonを見つけられるように設定
    VPYTHON_BYPASS="manually managed inventory"

WORKDIR /workspace