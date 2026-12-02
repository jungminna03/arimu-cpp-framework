#pragma once

#include "ArimuFramework/Common.hpp"
#include "ArimuFramework/Flow/SceneLoader.hpp"
#include "ArimuFramework/Input/InputManager.hpp"
#include "ArimuFramework/UI/LoadingScreen.hpp"

namespace ArimuFramework
{
	// The services of the whole app (exe-unity-framework: RootLifetimeScope). Lives from start to quit; the parent of every
	// SceneContext. Put game-wide state (player data ...) in your own struct next to it.
	//
	// Hand-written dependency injection: the game's MetaGame owns one AppContext and passes it by reference to each core loop.
	// It cannot be copied.
	class AppContext
	{
	public:
		explicit AppContext(std::unique_ptr<LoadingScreen> loadingScreen = nullptr);
		AppContext(const AppContext&) = delete;
		AppContext& operator=(const AppContext&) = delete;
		~AppContext();

	private:
		std::unique_ptr<LoadingScreen> m_loadingScreen; // declared first: `loading` refers to it

	public:
		LoadingScreen& loading;
		SceneLoader scenes;
		InputBindings inputBindings;
		InputSimulator inputSimulator;

		// Ticks every frame (C#: Observable.EveryUpdate()).
		R3::Observable<R3::Unit> Update() const { return R3::Observable<>::EveryUpdate(); }

		// Called by RunApp every frame.
		void UpdateFrame();
		void DrawFrame() const;
	};
}
