# CLAUDE.md

arimu-cpp-framework: exe-unity-framework (https://github.com/jungminna03/exe-unity-framework) in C++, made with
R3Cpp (https://github.com/jungminna03/R3Cpp) and Siv3D (OpenSiv3D 0.6.16). Public repository. Project Arimu runs on it.

## Rules (owner decisions, 2026-12-02 / 03)

- **Mirror exe-unity-framework.** Same classes and flow: MetaGame → `CoreLoop<TResult>::RunAsync` (cover → SceneContext →
  Construct → PrepareAsync → uncover → OnRunAsync → cover) → SceneResult. Same service names (InputManager, ResourceManager,
  SoundManager, UIManager, LoadingScreen, SceneLoader) and the same guarantees (input: ignore the subscribe frame, complete as
  canceled at scene end).
- **Dependency injection by hand, no container library.** `AppContext` (app-wide, exe: RootLifetimeScope) and `SceneContext`
  (one scene, exe: SceneScope) are plain structs that own their services; members are declared in dependency order.
  Both are non-copyable: always pass `AppContext&` / `SceneContext&` (never copy a service).
- **Async = R3Cpp only.** Flow with `co_await` (`R3::UniTask`), input / events with R3 streams. Keep R3Cpp's interface identical
  to R3; when the framework or the game needs something R3 has, add it to R3Cpp with the R3 name (see R3Cpp/CLAUDE.md).
- **Checks for every change:** build (Debug, 0 warnings outside Siv3D's ThirdParty), then run the sample with `--autoplay` and read
  `App/R3CppReport.txt` (self-check PASS, no leaks, no errors). Other tests may be skipped.
- Keep README.md / README.ko.md / README.ja.md in sync.

## Layout

```
framework/ArimuFramework/   Flow (App, AppContext, SceneContext, SceneLoader, CoreLoop), Input, Resource, Sound, UI
sample/                     the exe-unity-framework sample: MetaGame, Title, Ingame, ConfirmPopup, --autoplay
App/                        working directory: Resource.rc, icon, resources/ (engine/ is copied in, not committed)
cmake/Siv3D.cmake           Siv3D lookup + arimu_framework_add_game()
```

## Style

English comments (public repo), tabs, Allman braces, `m_` members, Siv3D types (`String`, `Array`, `RectF` ...) in framework
code, `R3::` always qualified. Commit prefixes: `[ADD]`, `[FIX]`, `[REFACTOR]`, `[DOCS]`.
