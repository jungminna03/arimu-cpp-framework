# arimu-cpp-framework

🌏 **English** · [한국어](README.ko.md) · [日本語](README.ja.md)

The C++ version of **[exe-unity-framework](https://github.com/jungminna03/exe-unity-framework)** — a framework for building
small games quickly — made with two libraries:

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — my C++ port of Cysharp/R3 with the UniTask async model (reactive streams + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — the C++ game engine

## Why

exe-unity-framework (Unity, R3 + UniTask) let me build small games fast: the whole game is a short `await` loop over scenes,
each scene's flow reads top to bottom, and input is a set of reactive streams you turn into values and pick from.
This repository brings the same structure to C++. C++ had no UniTask-like async library for game loops, so I wrote
R3Cpp first and built this framework on top of it.

## The structure

```
MetaGame (your game)            while (next != Quit) next = co_await XxxLoop{}.RunAsync(app, ct);
 │  AppContext&                 app-wide services (exe: RootLifetimeScope)
 ▼                                loading screen, scene loader, input bindings
CoreLoop<TResult>::RunAsync     cover -> new SceneContext -> Construct -> PrepareAsync -> uncover -> OnRunAsync -> cover
 │  SceneContext&               one scene's services (exe: SceneScope), destroyed with the scene
 ▼                                ResourceManager · SoundManager · InputManager · UIManager
OnRunAsync                      co_return co_await Merge(Submit -> Ingame, Cancel -> Quit).FirstAsync(ct);
```

**Dependency injection is done by hand** — no container library. `AppContext` and `SceneContext` are plain structs that own
their services. They cannot be copied, so everything receives them by reference (a copy would duplicate a service).
A scene's services are created in order and destroyed in reverse when the scene ends, under the loading screen.

| exe-unity-framework (Unity) | arimu-cpp-framework (C++) |
|---|---|
| `RootLifetimeScope` (VContainer) | `AppContext` |
| `SceneScope` + `[Inject]` | `SceneContext` + `Construct(SceneContext&)` |
| `MetaGame.RunAsync` | your `MetaGame::RunAsync` (see `sample/Main.cpp`) |
| `CoreLoop` (`PrepareAsync`, `OnRunAsync`) | `CoreLoop<TResult>` (same) |
| `SceneResult` | your enum, e.g. `Sample::SceneResult` |
| `SceneLoader`, `LoadingScreen` | same names |
| `InputManager` (Submit / Cancel / Pause streams + 2 guarantees) | same, `Submit()` / `Cancel()` / `Pause()` |
| `ResourceManager` (Resources, cached, deduplicated, scene-scoped) | same, files under `App/resources/` (Texture, Audio) |
| `SoundManager` (BGM one, SFX pooled with handles) | same |
| `UIManager`, `UIScene`, `UIPopup`, `WhileOpen` | same; UIs are C++ classes instead of prefabs |
| `ConfirmPopup.AskAsync` | same (`sample/Utils/ConfirmPopup.cpp`) |

The input guarantees are the same as in exe-unity-framework:
1. a press in the frame you subscribed is ignored (one key press is never handled twice), and
2. when the scene ends, every input stream completes as canceled (leftover subscriptions are released).

## Sample

`sample/` is the exe-unity-framework sample in C++:

- **Title** — Enter / Space: start, Esc: quit
- **Ingame** — Esc: "Return to the title?" popup (Yes / No buttons, or Enter / Esc)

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

Run it with `--autoplay` to let it press the keys by itself (title → ingame → pause → no → pause → yes → title → quit).
In Debug builds R3Cpp's built-in diagnostics write `App/R3CppReport.txt` at exit (self-check, benchmark, memory, speed, safety).

## Build

Requirements: Windows, Visual Studio 2022+ (MSVC), CMake 3.24+, [OpenSiv3D 0.6.16](https://siv3d.github.io/).

1. Siv3D is found at `-DSIV3D_DIR`, `C:/Siv3D_0.6.16`, or the `SIV3D_0_6_16` environment variable.
2. Siv3D's engine resources (`App/engine`, shaders and fonts embedded by `App/Resource.rc`) are not in this repository.
   Copy the `engine` folder of any Siv3D project into `App/engine`, or pass `-DSIV3D_ENGINE_DIR=<a Siv3D project>/App/engine`.
3. R3Cpp is fetched from GitHub (tag `v0.1.2`). Use `-DR3CPP_SOURCE_DIR=<path>` for a local checkout.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<path>/App/engine
cmake --build build
cd App && "ArimuFrameworkSample(debug).exe" --autoplay
```

Use it in your game: `add_subdirectory(arimu-cpp-framework)` with `-DARIMU_FRAMEWORK_BUILD_SAMPLE=OFF`, link
`ArimuFramework::ArimuFramework`, and build your exe with `arimu_framework_add_game(<target> APP_DIR <dir> SOURCES ...)`.

`RunApp(settings, GameMain)` takes optional hooks for what a real game needs around the framework:

```cpp
ArimuFramework::AppSettings settings{ .title = U"My Game", .sceneSize = { 1920, 1080 } };
settings.setup             = [] { /* fonts, window style, preloads */ };
settings.makeLoadingScreen = [] { return std::make_unique<MyLoadingScreen>(); }; // derive from LoadingScreen
settings.beforeFrame       = [] { /* debug keys, every frame before R3 runs it */ };
settings.drawFrame         = [](const auto& draw) { /* render target, overlays */ draw(); };
```

## Status

v0.2.0 — `AppSettings` hooks (setup / loading screen / before-frame / draw-frame) and a replaceable `LoadingScreen`
(virtual), added while porting Project Arimu. Requires R3Cpp v0.1.2.
v0.1.0 — the exe-unity-framework core: flow, contexts, input, resources, sound, UI (scene / popups / button), loading screen.
It is developed together with my game Project Arimu, which runs on it.

## License

MIT. Siv3D and R3Cpp have their own MIT licenses.
