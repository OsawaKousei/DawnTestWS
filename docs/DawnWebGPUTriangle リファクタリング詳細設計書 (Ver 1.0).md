# **DawnWebGPUTriangle リファクタリング詳細設計書 (Ver 1.0)**

## **1\. 概要**

本リファクタリングの目的は、現在混在している「ウィンドウ管理 (GLFW)」と「グラフィックス描画 (WebGPU/Dawn)」の責務を分離し、将来的な機能拡張（USDパイプラインの統合、マルチプラットフォーム対応、ヘッドレス実行など）に耐えうる堅牢な基盤を構築することである。

## **2\. アーキテクチャ概要**

システムを以下の3つの階層（サービス）に分離する。

| クラス名 | 役割 | 依存関係 |
| :---- | :---- | :---- |
| **WindowService** | GLFWを使用したOSウィンドウのライフサイクル管理、イベントポーリング。 | GLFWのみ |
| **GraphicsService** | WebGPU (Dawn) インスタンス、デバイス、パイプラインの管理および描画コマンドの発行。 | WebGPU (Dawn) のみ |
| **ApplicationService** | 上記2つのサービスを統合し、メインループを駆動する。プラットフォーム固有の結合処理（Surface生成）を担当。 | WindowService, GraphicsService, GLFW (Native) |

### **コンポーネント図**

コード スニペット

graph TD  
    App\[ApplicationService\] \--\>|Owns & Polls| Win\[WindowService\]  
    App \--\>|Owns & Commands| Gfx\[GraphicsService\]  
    App \-.-\>|Binds Surface| GLFW\_Native\[GLFW Native API\]  
      
    Win \--\>|Wraps| GLFW\[GLFW Library\]  
    Gfx \--\>|Wraps| Dawn\[WebGPU / Dawn\]

## **3\. クラス詳細設計**

### **3.1 WindowService (既存改修)**

**責務:** OSウィンドウの生成、破棄、イベント取得。WebGPUへの依存を完全に排除する。

* **変更点:**  
  * 現状のインターフェースを維持するが、WebGPUに関連する処理が含まれている場合は削除する。  
  * 純粋な GLFW ラッパーとして機能させる。  
* **主要インターフェース:**  
  C++  
  class WindowService {  
  public:  
      static tl::expected\<unique\_ptr\<WindowService\>, string\> create(const WindowConfig& config);  
      GLFWwindow\* getWindow() const; // 生ポインタは ApplicationService でのみ使用を許可  
      bool shouldClose() const;  
      void pollEvents() const;  
      pair\<int, int\> getFramebufferSize() const;  
  };

### **3.2 GraphicsService (大幅改修)**

**責務:** WebGPUリソースの管理と描画。GLFWへの依存（GLFWwindow\* の受け渡しなど）を排除し、抽象化された wgpu::Surface に対して描画を行う。

* **ライフサイクル:**  
  1. **Create:** wgpu::Instance のみを作成する。  
  2. **InitializeDevice:** 外部から wgpu::Surface を受け取り、Adapter/Device の選択とパイプライン構築を行う。  
* **主要インターフェース:**  
  C++  
  class GraphicsService {  
  public:  
      // Phase 1: インスタンス作成のみ  
      static tl::expected\<unique\_ptr\<GraphicsService\>, string\> create();

      // Phase 2: サーフェスを受け取ってデバイス初期化 (遅延初期化)  
      tl::expected\<void, string\> initializeDevice(wgpu::Surface surface, int width, int height);

      // 統合層のためのアクセサ  
      const wgpu::Instance& getInstance() const;

      void resize(int width, int height);  
      void render();  
  };

### **3.3 ApplicationService (新規作成)**

**責務:** アプリケーションの構成ルート（Composition Root）。プラットフォーム固有の処理（GLFWウィンドウハンドルからDawnサーフェスへの変換）をカプセル化する。

* **実装要件:**  
  * src/application\_service.cpp 内でのみ \#define GLFW\_EXPOSE\_NATIVE\_X11 (または他OS用マクロ) を定義し、glfw3native.h をインクルードする。  
  * **時間管理:** 現フェーズ（Phase 1）では実装しない。  
  * **ループ構造:** 「入力処理 (pollEvents)」→「状態同期 (resize)」→「描画 (render)」の順で実行する。  
* **初期化フロー:**  
  1. WindowService::create() を呼ぶ。  
  2. GraphicsService::create() を呼ぶ（Instance生成）。  
  3. **\[重要\]** WindowService からネイティブウィンドウ情報を、GraphicsService から Instance を取得し、wgpu::Surface を生成する。  
  4. 生成した Surface を GraphicsService::initializeDevice() に渡す。  
* **主要インターフェース:**  
  C++  
  class ApplicationService {  
  public:  
      static tl::expected\<unique\_ptr\<ApplicationService\>, string\> create(const WindowConfig& config);  
      void run(); // メインループ  
  };

## **4\. ファイル構成とビルド定義**

### **4.1 ディレクトリ構造案**

Plaintext

src/  
├── main.cpp                \# エントリーポイント（ApplicationServiceを呼び出すのみ）  
├── window\_config.hpp       \# 設定構造体  
├── window\_service.hpp/cpp  \# ウィンドウ管理  
├── graphics\_service.hpp/cpp \# 描画管理（GLFW依存なし）  
└── application\_service.hpp/cpp \# 統合サービス（新規）

### **4.2 CMakeLists.txt 変更方針**

* src/application\_service.cpp をソースリストに追加する。  
* DawnTriangle ターゲットに対し、GLFW\_EXPOSE\_NATIVE\_X11 の定義が必要であれば追加する（ソースコード側でdefineする場合は不要だが、CMakeで管理する方が望ましい場合もある）。

## **5\. 実装ステップと注意点**

### **Step 1: GraphicsService の独立化**

* graphics\_service.hpp から \#include \<GLFW/glfw3.h\> を削除し、webgpu/webgpu\_cpp.h のみに依存するように修正する。  
* コンストラクタまたは初期化関数での GLFWwindow\* の引数を廃止する。

### **Step 2: ApplicationService の実装**

* glfwGetX11Display 等のプラットフォーム固有関数を使用するため、適切な \#ifdef ガードまたはCMake設定を確認する（現在はLinux/X11ターゲット）。  
* エラーハンドリングには既存の tl::expected を一貫して使用する。

### **Step 3: エントリーポイントの差し替え**

* main.cpp のロジックを ApplicationService に移譲し、main 関数自体は数行で終わるようにする。

## **6\. 将来の拡張性への考慮 (Context)**

本設計は \[USD-WebGPU開発計画書: Phase 2\] への移行を前提としている。  
将来的に ApplicationService は、WindowService と GraphicsService の間に SceneStage (データ層) や ResourceManager を保持し、Updateループ内でデータの同期を行う役割へと進化する。  
