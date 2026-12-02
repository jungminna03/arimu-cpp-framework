#pragma once

#include <ArimuFramework/ArimuFramework.hpp>
#include "SceneResult.hpp"

namespace Sample
{
	// Title: scene UI + BGM. Submit (Enter / Space) = play, Cancel (Esc) = quit.
	class TitleLoop final : public ArimuFramework::CoreLoop<SceneResult>
	{
	protected:
		R3::UniTask<> PrepareAsync(R3::CancellationToken cancellationToken) override;
		R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken cancellationToken) override;
	};

	class TitleSceneUI final : public ArimuFramework::UIScene
	{
	public:
		void Draw() const override;
	};
}
