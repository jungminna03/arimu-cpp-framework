#pragma once

#include "ArimuFramework/Common.hpp"
#include "ArimuFramework/UI/LoadingScreen.hpp"

namespace ArimuFramework
{
	// What a core loop draws under its UI (the game world). CoreLoop<T> implements it.
	class ICoreLoopView
	{
	public:
		virtual ~ICoreLoopView() = default;
		virtual void Draw() const = 0;
	};

	// Opens scenes and covers the switch with the loading screen (one per app, in AppContext).
	// CoreLoop::RunAsync uses it; you rarely call it yourself.
	class SceneLoader
	{
	public:
		explicit SceneLoader(LoadingScreen& loading)
			: m_loading{ loading } {}

		// Covers the screen (no-op if already covered).
		R3::UniTask<> ShowLoadingAsync(R3::CancellationToken cancellationToken) { return m_loading.ShowAsync(std::move(cancellationToken)); }

		// Uncovers (no-op if not covered).
		R3::UniTask<> HideLoadingAsync(R3::CancellationToken cancellationToken) { return m_loading.HideAsync(std::move(cancellationToken)); }

		void SetProgress(double value) { m_loading.SetProgress(value); }

		// The scene being shown (nullptr between scenes).
		SceneContext* CurrentScene() const noexcept { return m_scene; }
		const ICoreLoopView* CurrentLoop() const noexcept { return m_loop; }

		// While the returned object lives, this scene is the current one (drawn and updated every frame).
		class OpenScene
		{
		public:
			OpenScene(SceneLoader& loader, SceneContext& scene, const ICoreLoopView& loop)
				: m_loader{ &loader }
			{
				loader.m_scene = &scene;
				loader.m_loop = &loop;
			}

			OpenScene(const OpenScene&) = delete;
			OpenScene& operator=(const OpenScene&) = delete;

			~OpenScene()
			{
				m_loader->m_scene = nullptr;
				m_loader->m_loop = nullptr;
			}

		private:
			SceneLoader* m_loader;
		};

	private:
		LoadingScreen& m_loading;
		SceneContext* m_scene = nullptr;
		const ICoreLoopView* m_loop = nullptr;
	};
}
