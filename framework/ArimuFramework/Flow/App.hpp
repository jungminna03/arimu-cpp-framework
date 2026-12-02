#pragma once

#include "ArimuFramework/Flow/AppContext.hpp"

namespace ArimuFramework
{
	struct AppSettings
	{
		String title = U"Arimu Framework Game";
		Size sceneSize{ 1280, 720 };
		ColorF background{ 0.08, 0.09, 0.13 };

		// R3Cpp's built-in diagnostics (Debug: on, writes R3CppReport.txt at exit).
		R3::DiagnosticsOptions diagnostics{};

		// ---- hooks (all optional) ----

		// After the framework's window / R3 setup, before the AppContext is made (fonts, window style, preloads ...).
		std::function<void()> setup;

		// Your own loading screen (derive from LoadingScreen). nullptr = the default fade.
		std::function<std::unique_ptr<LoadingScreen>()> makeLoadingScreen;

		// Every frame, before R3 runs the frame (debug keys ...).
		std::function<void()> beforeFrame;

		// Wraps the frame's drawing (render targets, overlays ...). Call draw() inside. nullptr = just draw().
		std::function<void(const std::function<void()>& draw)> drawFrame;
	};

	// The game's entry: receives the app context and a token canceled when the window closes. Return when the game quits.
	using GameMain = std::function<R3::UniTask<>(AppContext& app, R3::CancellationToken cancellationToken)>;

	// Runs the app: window, R3 providers (frame / time), the AppContext, and the main loop.
	//   void Main()
	//   {
	//       ArimuFramework::RunApp({}, [](ArimuFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
	//           MetaGame game{ app };
	//           co_await game.RunAsync(ct);
	//       });
	//   }
	void RunApp(const AppSettings& settings, GameMain gameMain);
}
