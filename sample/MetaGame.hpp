#pragma once

#include <ArimuFramework/ArimuFramework.hpp>
#include "SceneResult.hpp"

namespace Sample
{
	// The whole game flow: a shallow state machine over scenes.
	// State = core loop, transition = the SceneResult it returns. Quit ends the game.
	class MetaGame
	{
	public:
		explicit MetaGame(ArimuFramework::AppContext& app)
			: m_app{ app } {}

		R3::UniTask<> RunAsync(R3::CancellationToken cancellationToken);

	private:
		ArimuFramework::AppContext& m_app;
	};
}
