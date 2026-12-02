# arimu-cpp-framework

🌏 [English](README.md) · **한국어** · [日本語](README.ja.md)

소규모 게임을 빠르게 만들 수 있는 프레임워크 **[exe-unity-framework](https://github.com/jungminna03/exe-unity-framework)**의 C++판입니다.
두 라이브러리로 만들었습니다.

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3를 C++로 옮기고 UniTask 비동기 모델을 함께 담은 라이브러리 (리액티브 스트림 + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — C++ 게임 엔진

## 만든 이유

exe-unity-framework(Unity, R3 + UniTask)로 소규모 게임을 빠르게 만들 수 있었습니다. 게임 전체는 씬을 도는 짧은 `await` 루프이고,
씬마다 흐름은 위에서 아래로 읽히며, 입력은 값으로 바꾸고 고르는 리액티브 스트림입니다.
이 저장소는 같은 구조를 C++로 옮긴 것입니다. C++에는 게임 루프용 UniTask 같은 비동기 라이브러리가 없어서, 먼저 R3Cpp를 만들고 그 위에 이 프레임워크를 만들었습니다.

## 구조

```
MetaGame (내 게임)              while (next != Quit) next = co_await XxxLoop{}.RunAsync(app, ct);
 │  AppContext&                 앱 전체 서비스 (exe: RootLifetimeScope)
 ▼                                로딩 화면, 씬 로더, 입력 할당
CoreLoop<TResult>::RunAsync     덮기 -> 새 SceneContext -> Construct -> PrepareAsync -> 걷기 -> OnRunAsync -> 덮기
 │  SceneContext&               씬 하나의 서비스 (exe: SceneScope), 씬과 함께 사라짐
 ▼                                ResourceManager · SoundManager · InputManager · UIManager
OnRunAsync                      co_return co_await Merge(Submit -> Ingame, Cancel -> Quit).FirstAsync(ct);
```

**의존성 주입은 컨테이너 라이브러리 없이 손으로 합니다.** `AppContext`와 `SceneContext`는 서비스를 직접 들고 있는 평범한 구조체입니다.
복사할 수 없게 막아 두었기 때문에 모두 참조로 받습니다 (복사하면 서비스가 둘이 됩니다).
씬의 서비스는 차례대로 만들어지고, 씬이 끝날 때 로딩 화면 아래에서 거꾸로 정리됩니다.

| exe-unity-framework (Unity) | arimu-cpp-framework (C++) |
|---|---|
| `RootLifetimeScope` (VContainer) | `AppContext` |
| `SceneScope` + `[Inject]` | `SceneContext` + `Construct(SceneContext&)` |
| `MetaGame.RunAsync` | 내 `MetaGame::RunAsync` (`sample/Main.cpp` 참고) |
| `CoreLoop` (`PrepareAsync`, `OnRunAsync`) | `CoreLoop<TResult>` (같음) |
| `SceneResult` | 내 enum (예: `Sample::SceneResult`) |
| `SceneLoader`, `LoadingScreen` | 같은 이름 |
| `InputManager` (Submit / Cancel / Pause 스트림 + 보장 2가지) | 같음, `Submit()` / `Cancel()` / `Pause()` |
| `ResourceManager` (Resources, 캐시, 중복 요청 합침, 씬 단위) | 같음, `App/resources/` 아래 파일 (Texture, Audio) |
| `SoundManager` (BGM 하나, SFX 풀링 + 핸들) | 같음 |
| `UIManager`, `UIScene`, `UIPopup`, `WhileOpen` | 같음, UI는 프리팹 대신 C++ 클래스 |
| `ConfirmPopup.AskAsync` | 같음 (`sample/Utils/ConfirmPopup.cpp`) |

입력 보장도 exe-unity-framework와 같습니다.
1. 구독한 그 프레임의 입력은 받지 않습니다 (키 한 번이 두 번 처리되지 않음).
2. 씬이 끝나면 모든 입력 스트림이 취소로 끝납니다 (남은 구독이 정리됨).

## 샘플

`sample/`은 exe-unity-framework의 샘플을 C++로 옮긴 것입니다.

- **타이틀** — Enter / Space: 시작, Esc: 종료
- **인게임** — Esc: "타이틀로 돌아갈까요?" 팝업 (예 / 아니오 버튼, 또는 Enter / Esc)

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

`--autoplay`로 실행하면 키를 스스로 누릅니다 (타이틀 → 인게임 → 일시 정지 → 아니오 → 일시 정지 → 예 → 타이틀 → 종료).
디버그 빌드에서는 끝날 때 R3Cpp의 내장 진단이 `App/R3CppReport.txt`를 씁니다 (자체 점검, 벤치마크, 메모리, 속도, 안정성).

## 빌드

필요한 것: Windows, Visual Studio 2022 이상(MSVC), CMake 3.24 이상, [OpenSiv3D 0.6.16](https://siv3d.github.io/)

1. Siv3D는 `-DSIV3D_DIR`, `C:/Siv3D_0.6.16`, 환경 변수 `SIV3D_0_6_16` 순으로 찾습니다.
2. Siv3D 엔진 리소스(`App/engine`, `App/Resource.rc`가 셰이더 · 폰트를 넣음)는 이 저장소에 없습니다.
   아무 Siv3D 프로젝트의 `engine` 폴더를 `App/engine`에 복사하거나, `-DSIV3D_ENGINE_DIR=<Siv3D 프로젝트>/App/engine`을 넘기세요.
3. R3Cpp는 GitHub에서 받습니다 (태그 `v0.1.2`). 로컬 사본을 쓰려면 `-DR3CPP_SOURCE_DIR=<경로>`.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<경로>/App/engine
cmake --build build
cd App && "ArimuFrameworkSample(debug).exe" --autoplay
```

내 게임에서 쓰기: `-DARIMU_FRAMEWORK_BUILD_SAMPLE=OFF`로 `add_subdirectory(arimu-cpp-framework)` 하고,
`ArimuFramework::ArimuFramework`를 링크한 뒤 `arimu_framework_add_game(<target> APP_DIR <dir> SOURCES ...)`로 exe를 만듭니다.

`RunApp(settings, GameMain)`은 실제 게임이 프레임워크 바깥에서 필요한 일을 위한 훅을 받습니다 (모두 선택):

```cpp
ArimuFramework::AppSettings settings{ .title = U"My Game", .sceneSize = { 1920, 1080 } };
settings.setup             = [] { /* 폰트, 창 스타일, 미리 읽기 */ };
settings.makeLoadingScreen = [] { return std::make_unique<MyLoadingScreen>(); }; // LoadingScreen을 상속
settings.beforeFrame       = [] { /* 디버그 키. 매 프레임 R3가 돌리기 전 */ };
settings.drawFrame         = [](const auto& draw) { /* 렌더 타깃, 오버레이 */ draw(); };
```

## 현재 상태

v0.2.0 — `AppSettings` 훅(setup / 로딩 화면 / 프레임 전 / 프레임 그리기)과 바꿔 끼울 수 있는 `LoadingScreen`(virtual).
Project Arimu를 옮기면서 추가했습니다. R3Cpp v0.1.2가 필요합니다.
v0.1.0 — exe-unity-framework의 핵심: 흐름, 컨텍스트, 입력, 리소스, 사운드, UI(씬 / 팝업 / 버튼), 로딩 화면.
이 위에서 도는 제 게임 Project Arimu와 함께 개발합니다.

## 라이선스

MIT. Siv3D와 R3Cpp는 각자의 MIT 라이선스를 따릅니다.
