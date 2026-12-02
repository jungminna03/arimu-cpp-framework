#include <ArimuFramework/ArimuFramework.hpp>
#include "Ingame/IngameLoop.hpp"
#include "MetaGame.hpp"
#include "Title/TitleLoop.hpp"

using namespace std::chrono_literals;

namespace Sample
{
	R3::UniTask<> MetaGame::RunAsync(R3::CancellationToken cancellationToken)
	{
		SceneResult next = SceneResult::Title; // the first scene
		while (next != SceneResult::Quit)
		{
			switch (next)
			{
			case SceneResult::Title:
			{
				TitleLoop loop;
				next = co_await loop.RunAsync(m_app, cancellationToken);
				break;
			}
			case SceneResult::Ingame:
			{
				IngameLoop loop;
				next = co_await loop.RunAsync(m_app, cancellationToken);
				break;
			}
			default:
				next = SceneResult::Quit;
				break;
			}
		}
	}

	// `--autoplay`: presses the inputs by itself (title -> ingame -> pause -> yes -> title -> quit) and quits.
	// Used to check the whole flow (and R3Cpp's diagnostics report) without a person.
	R3::UniTask<> AutoPlayAsync(ArimuFramework::AppContext& app, R3::CancellationToken cancellationToken)
	{
		const auto press = [&app](ArimuFramework::InputAction action) { app.inputSimulator.Press(action); };
		co_await R3::UniTask<>::Delay(1.5s, cancellationToken);
		press(ArimuFramework::InputAction::Submit); // title -> ingame
		co_await R3::UniTask<>::Delay(3s, cancellationToken);
		press(ArimuFramework::InputAction::Pause);  // popup
		co_await R3::UniTask<>::Delay(0.8s, cancellationToken);
		press(ArimuFramework::InputAction::Cancel); // "No": keep playing
		co_await R3::UniTask<>::Delay(0.8s, cancellationToken);
		press(ArimuFramework::InputAction::Pause);  // popup again
		co_await R3::UniTask<>::Delay(0.8s, cancellationToken);
		press(ArimuFramework::InputAction::Submit); // "Yes": back to title
		co_await R3::UniTask<>::Delay(2s, cancellationToken);
		press(ArimuFramework::InputAction::Cancel); // quit
	}
}

void Main()
{
	ArimuFramework::AppSettings settings;
	settings.title = U"arimu-cpp-framework sample";

	const bool autoplay = System::GetCommandLineArgs().contains(U"--autoplay");

	ArimuFramework::RunApp(settings, [autoplay](ArimuFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
		if (autoplay)
		{
			Sample::AutoPlayAsync(app, ct).Forget();
		}
		Sample::MetaGame game{ app };
		co_await game.RunAsync(ct);
	});
}
