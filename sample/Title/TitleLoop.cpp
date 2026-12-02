#include "Title/TitleLoop.hpp"

namespace Sample
{
	// Scene UI and BGM are ready behind the loading screen -> the screen is complete when it lifts.
	R3::UniTask<> TitleLoop::PrepareAsync(R3::CancellationToken cancellationToken)
	{
		co_await Scene().ui.SetSceneUIAsync<TitleSceneUI>(cancellationToken);
		co_await Scene().sound.PlayBgmAsync(U"TitleBGM", cancellationToken);
	}

	R3::UniTask<SceneResult> TitleLoop::OnRunAsync(R3::CancellationToken cancellationToken)
	{
		// Turn inputs into "where to go", then take the first one.
		co_return co_await R3::Observable<>::Merge(
			Scene().input.Submit().Select([](R3::Unit) { return SceneResult::Ingame; }),
			Scene().input.Cancel().Select([](R3::Unit) { return SceneResult::Quit; })).FirstAsync(cancellationToken);
	}

	void TitleSceneUI::Draw() const
	{
		const Font& font = FontAsset(ArimuFramework::FrameworkFontName);
		font(U"arimu-cpp-framework").drawAt(64, Scene::CenterF().movedBy(0, -80), ColorF{ 1.0 });
		font(U"Siv3D + R3Cpp").drawAt(28, Scene::CenterF().movedBy(0, -20), ColorF{ 0.75, 0.8, 1.0 });
		const double blink = 0.55 + 0.45 * Periodic::Sine0_1(1.6s);
		font(U"Enter / Space : Start      Esc : Quit").drawAt(26, Scene::CenterF().movedBy(0, 110), ColorF{ 1.0, blink });
	}
}
