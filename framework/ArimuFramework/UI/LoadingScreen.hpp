#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	// The font every framework widget uses (registered by RunApp).
	inline constexpr StringView FrameworkFontName = U"ArimuFramework.Font";

	// Covers the screen while the scene changes. One per app (AppContext), kept across scenes.
	// SceneLoader uses it: ShowAsync -> (new scene, CoreLoop::PrepareAsync) -> HideAsync.
	// A game can bring its own look: derive from it, override the virtual functions, and return it from
	// AppSettings::makeLoadingScreen.
	class LoadingScreen
	{
	public:
		double fadeSeconds = 0.2;
		double minShowSeconds = 0.4; // stays at least this long even if loading is fast (no flicker)

		LoadingScreen() = default;
		LoadingScreen(const LoadingScreen&) = delete;
		LoadingScreen& operator=(const LoadingScreen&) = delete;
		virtual ~LoadingScreen() = default;

		// True while covered or covering / uncovering (input does not reach the scene UI).
		virtual bool IsShown() const noexcept { return m_shown; }

		// Covers the screen (fade in). Returns immediately if already covered.
		virtual R3::UniTask<> ShowAsync(R3::CancellationToken cancellationToken);

		// Uncovers (fade out) after minShowSeconds. Returns immediately if not covered.
		virtual R3::UniTask<> HideAsync(R3::CancellationToken cancellationToken);

		// Covers instantly (first frame of the game).
		virtual void CoverInstantly();

		virtual void SetProgress(double value) { m_progress = Clamp(value, 0.0, 1.0); }

		virtual void Draw() const;

	private:
		R3::UniTask<> FadeAsync(double from, double to, R3::CancellationToken cancellationToken);

		bool m_shown = false;
		double m_alpha = 0.0;
		double m_progress = 0.0;
		double m_shownAt = 0.0;
	};
}
