#pragma once

#include "ArimuFramework/Common.hpp"
#include "ArimuFramework/Input/InputManager.hpp"
#include "ArimuFramework/Resource/ResourceManager.hpp"
#include "ArimuFramework/Sound/SoundManager.hpp"
#include "ArimuFramework/UI/UIManager.hpp"

namespace ArimuFramework
{
	// The services of one scene (exe-unity-framework: SceneScope). CoreLoop::RunAsync creates it and destroys it when the
	// core loop ends — under the loading screen — so everything below is cleaned up with the scene.
	//
	// Dependency injection is done by hand: this is a plain container passed by reference. It cannot be copied
	// (a copy would duplicate services), so every user holds a SceneContext&.
	//
	// Members are created top to bottom and destroyed bottom to top:
	//   resources -> sound (uses resources) -> input -> ui (makes UIs with this context)
	class SceneContext
	{
	public:
		explicit SceneContext(AppContext& app);
		SceneContext(const SceneContext&) = delete;
		SceneContext& operator=(const SceneContext&) = delete;
		~SceneContext();

		AppContext& app;

		ResourceManager resources;
		SoundManager sound;
		InputManager input;
		UIManager ui;

		// Canceled when the scene ends (C#: scope.destroyCancellationToken).
		R3::CancellationToken Token() const noexcept { return m_lifetime.Token(); }

	private:
		R3::CancellationTokenSource m_lifetime;
	};
}
