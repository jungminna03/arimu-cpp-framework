# arimu-cpp-framework

🌏 [English](README.md) · [한국어](README.ko.md) · **日本語**

小規模なゲームを素早く作れるフレームワーク **[exe-unity-framework](https://github.com/jungminna03/exe-unity-framework)** の C++ 版です。
2つのライブラリで作りました。

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 を C++ に移植し、UniTask の非同期モデルを組み合わせたライブラリ(リアクティブストリーム + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)**(OpenSiv3D 0.6.16)— C++ のゲームエンジン

## 作った理由

exe-unity-framework(Unity, R3 + UniTask)で小規模なゲームを素早く作れました。ゲーム全体はシーンを回す短い `await` ループで、
シーンごとの流れは上から下へ読め、入力は値に変えて選ぶリアクティブストリームです。
このリポジトリは同じ構造を C++ に持ち込みます。C++ にはゲームループ向けの UniTask のような非同期ライブラリがなかったので、先に R3Cpp を作り、その上にこのフレームワークを作りました。

## 構造

```
MetaGame (自分のゲーム)         while (next != Quit) next = co_await XxxLoop{}.RunAsync(app, ct);
 │  AppContext&                 アプリ全体のサービス (exe: RootLifetimeScope)
 ▼                                ローディング画面、シーンローダー、入力割り当て
CoreLoop<TResult>::RunAsync     覆う -> 新しい SceneContext -> Construct -> PrepareAsync -> 外す -> OnRunAsync -> 覆う
 │  SceneContext&               1シーンのサービス (exe: SceneScope)、シーンと一緒に破棄
 ▼                                ResourceManager · SoundManager · InputManager · UIManager
OnRunAsync                      co_return co_await Merge(Submit -> Ingame, Cancel -> Quit).FirstAsync(ct);
```

**依存性注入はコンテナライブラリなしで手書きです。** `AppContext` と `SceneContext` はサービスを直接持つ普通の構造体です。
コピーできないようにしているので、すべて参照で受け取ります(コピーするとサービスが2つになります)。
シーンのサービスは順に作られ、シーンの終わりにローディング画面の下で逆順に片付けられます。

| exe-unity-framework (Unity) | arimu-cpp-framework (C++) |
|---|---|
| `RootLifetimeScope` (VContainer) | `AppContext` |
| `SceneScope` + `[Inject]` | `SceneContext` + `Construct(SceneContext&)` |
| `MetaGame.RunAsync` | 自分の `MetaGame::RunAsync`(`sample/Main.cpp` 参照) |
| `CoreLoop` (`PrepareAsync`, `OnRunAsync`) | `CoreLoop<TResult>`(同じ) |
| `SceneResult` | 自分の enum(例: `Sample::SceneResult`) |
| `SceneLoader`, `LoadingScreen` | 同じ名前 |
| `InputManager`(Submit / Cancel / Pause ストリーム + 2つの保証) | 同じ、`Submit()` / `Cancel()` / `Pause()` |
| `ResourceManager`(Resources、キャッシュ、重複要求の統合、シーン単位) | 同じ、`App/resources/` 以下のファイル(Texture, Audio) |
| `SoundManager`(BGM は1つ、SFX はプール + ハンドル) | 同じ |
| `UIManager`, `UIScene`, `UIPopup`, `WhileOpen` | 同じ、UI はプレハブの代わりに C++ クラス |
| `ConfirmPopup.AskAsync` | 同じ(`sample/Utils/ConfirmPopup.cpp`) |

入力の保証も exe-unity-framework と同じです。
1. 購読したそのフレームの入力は受け取りません(1回のキー入力が2回処理されることはない)。
2. シーンが終わると、すべての入力ストリームがキャンセルで終わります(残った購読は片付けられる)。

## サンプル

`sample/` は exe-unity-framework のサンプルを C++ に移したものです。

- **タイトル** — Enter / Space: 開始、Esc: 終了
- **インゲーム** — Esc: 「タイトルに戻りますか?」ポップアップ(はい / いいえ ボタン、または Enter / Esc)

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    while (true)
    {
        co_await Scene().input.Pause().FirstAsync(ct);
        const int handle = co_await Scene().ui.PopupUIAsync<ConfirmPopup>(ct);
        if (co_await Scene().ui.GetUI<ConfirmPopup>(handle)->AskAsync(U"Return to the title?", ct))
        {
            co_return SceneResult::Title;
        }
    }
}
```

`--autoplay` で実行すると自分でキーを押します(タイトル → インゲーム → ポーズ → いいえ → ポーズ → はい → タイトル → 終了)。
デバッグビルドでは終了時に R3Cpp の組み込み診断が `App/R3CppReport.txt` を書き出します(セルフチェック、ベンチマーク、メモリ、速度、安全性)。

## ビルド

必要なもの: Windows、Visual Studio 2022 以上(MSVC)、CMake 3.24 以上、[OpenSiv3D 0.6.16](https://siv3d.github.io/)

1. Siv3D は `-DSIV3D_DIR`、`C:/Siv3D_0.6.16`、環境変数 `SIV3D_0_6_16` の順に探します。
2. Siv3D のエンジンリソース(`App/engine`、`App/Resource.rc` がシェーダー・フォントを埋め込む)はこのリポジトリにありません。
   任意の Siv3D プロジェクトの `engine` フォルダを `App/engine` にコピーするか、`-DSIV3D_ENGINE_DIR=<Siv3D プロジェクト>/App/engine` を渡してください。
3. R3Cpp は GitHub から取得します(タグ `v0.1.2`)。ローカルのコピーを使うには `-DR3CPP_SOURCE_DIR=<パス>`。

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<パス>/App/engine
cmake --build build
cd App && "ArimuFrameworkSample(debug).exe" --autoplay
```

自分のゲームで使う: `-DARIMU_FRAMEWORK_BUILD_SAMPLE=OFF` で `add_subdirectory(arimu-cpp-framework)` し、
`ArimuFramework::ArimuFramework` をリンクして `arimu_framework_add_game(<target> APP_DIR <dir> SOURCES ...)` で exe を作ります。

`RunApp(settings, GameMain)` は、実際のゲームがフレームワークの外で必要とする処理のためのフックを受け取ります(すべて任意):

```cpp
ArimuFramework::AppSettings settings{ .title = U"My Game", .sceneSize = { 1920, 1080 } };
settings.setup             = [] { /* フォント、ウィンドウ設定、先読み */ };
settings.makeLoadingScreen = [] { return std::make_unique<MyLoadingScreen>(); }; // LoadingScreen を継承
settings.beforeFrame       = [] { /* デバッグキー。毎フレーム R3 が回す前 */ };
settings.drawFrame         = [](const auto& draw) { /* レンダーターゲット、オーバーレイ */ draw(); };
```

## 現状

v0.2.0 — `AppSettings` のフック(setup / ローディング画面 / フレーム前 / フレーム描画)と差し替え可能な `LoadingScreen`(virtual)。
Project Arimu の移植中に追加しました。R3Cpp v0.1.2 が必要です。
v0.1.0 — exe-unity-framework の中核: フロー、コンテキスト、入力、リソース、サウンド、UI(シーン / ポップアップ / ボタン)、ローディング画面。
この上で動く自作ゲーム Project Arimu と一緒に開発しています。

## ライセンス

MIT。Siv3D と R3Cpp はそれぞれの MIT ライセンスに従います。
