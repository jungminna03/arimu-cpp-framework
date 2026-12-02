#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	// The font every framework widget uses (registered by RunApp).
	inline constexpr StringView FrameworkFontName = U"ArimuFramework.Font";

	// Covers the screen while the scene changes. One per app (AppContext), kept across scenes.
	// SceneLoader uses it: ShowAsync -> (new scene, CoreLoop::PrepareAsync) -> HideAsync.
	class LoadingScreen
	{
	public:
		double fadeSeconds = 0.2;
		double minShowSeconds = 0.4; // stays at least this long even if loading is fast (no flicker)

		bool IsShown() const noexcept { return m_shown; }

		// Covers the screen (fade in). Returns immediately if already covered.
		R3::UniTask<> ShowAsync(R3::CancellationToken cancellationToken);

		// Uncovers (fade out) after minShowSeconds. Returns immediately if not covered.
		R3::UniTask<> HideAsync(R3::CancellationToken cancellationToken);

		// Covers instantly (first frame of the game).
		void CoverInstantly();

		void SetProgress(double value) { m_progress = Clamp(value, 0.0, 1.0); }

		void Draw() const;

	private:
		R3::UniTask<> FadeAsync(double from, double to, R3::CancellationToken cancellationToken);

		bool m_shown = false;
		double m_alpha = 0.0;
		double m_progress = 0.0;
		double m_shownAt = 0.0;
	};
}
