#pragma once

#include <ArimuFramework/ArimuFramework.hpp>
#include "SceneResult.hpp"

namespace Sample
{
	// Ingame: scene UI + BGM. Pause (Esc) = "Return to title?" popup. Yes -> title, No -> keep playing.
	class IngameLoop final : public ArimuFramework::CoreLoop<SceneResult>
	{
	public:
		void Draw() const override; // the "world" under the UI

	protected:
		R3::UniTask<> PrepareAsync(R3::CancellationToken cancellationToken) override;
		R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken cancellationToken) override;
	};

	class IngameSceneUI final : public ArimuFramework::UIScene
	{
	public:
		void Draw() const override;
	};
}
