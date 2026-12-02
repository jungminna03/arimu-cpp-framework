#include "Ingame/IngameLoop.hpp"
#include "Utils/ConfirmPopup.hpp"

using namespace std::chrono_literals;

namespace Sample
{
	R3::UniTask<> IngameLoop::PrepareAsync(R3::CancellationToken cancellationToken)
	{
		co_await Scene().ui.SetSceneUIAsync<IngameSceneUI>(cancellationToken);
		co_await Scene().sound.PlayBgmAsync(U"IngameBGM", cancellationToken);

		// Popups and SFX of this scene are loaded now -> they open / play in the same frame later.
		co_await R3::UniTask<>::WhenAll(
			Scene().ui.PreloadPopupsAsync<ConfirmPopup>(cancellationToken),
			Scene().sound.PreloadSfxAsync(cancellationToken, { U"PopupOpen" }));

		// Demo: heavy preparation (data, spawning ...). The loading screen covers it.
		co_await R3::UniTask<>::Delay(1s, cancellationToken);
	}

	R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken cancellationToken)
	{
		while (true)
		{
			co_await Scene().input.Pause().FirstAsync(cancellationToken);

			const int handle = co_await Scene().ui.PopupUIAsync<ConfirmPopup>(cancellationToken);
			ConfirmPopup* popup = Scene().ui.GetUI<ConfirmPopup>(handle);
			if (co_await popup->AskAsync(U"Return to the title?", cancellationToken))
			{
				co_return SceneResult::Title;
			}
		}
	}

	void IngameLoop::Draw() const
	{
		// A tiny "world": orbiting circles.
		const double t = Scene::Time();
		for (int i = 0; i < 12; ++i)
		{
			const double angle = t * 0.8 + i * Math::TwoPi / 12;
			Circle{ Scene::CenterF() + Vec2{ Math::Cos(angle), Math::Sin(angle) } * 180, 18 }.draw(HSV{ i * 30.0, 0.5, 0.95 });
		}
	}

	void IngameSceneUI::Draw() const
	{
		const Font& font = FontAsset(ArimuFramework::FrameworkFontName);
		font(U"Ingame").draw(40, Vec2{ 32, 24 }, ColorF{ 1.0 });
		font(U"Esc : Pause").draw(24, Vec2{ 32, 80 }, ColorF{ 0.8, 0.85, 1.0 });
	}
}
