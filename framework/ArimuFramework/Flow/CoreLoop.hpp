#pragma once

#include "ArimuFramework/Flow/AppContext.hpp"
#include "ArimuFramework/Flow/SceneContext.hpp"

namespace ArimuFramework
{
	// The flow inside one scene (exe-unity-framework: CoreLoop). MetaGame creates it and awaits RunAsync for "where next".
	//
	// RunAsync: cover with the loading screen -> new SceneContext (its services) -> Construct (injection)
	//           -> PrepareAsync (behind the loading screen) -> uncover -> OnRunAsync (the scene's flow) -> cover again
	//           -> the SceneContext is destroyed under the cover -> return where to go next.
	//
	//   class TitleLoop final : public CoreLoop<SceneResult>
	//   {
	//       R3::UniTask<> PrepareAsync(R3::CancellationToken ct) override { ... }
	//       R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken ct) override
	//       {
	//           co_return co_await R3::Observable<>::Merge(Scene().input.Submit().Select(...), ...).FirstAsync(ct);
	//       }
	//   };
	template <class TResult>
	class CoreLoop : public ICoreLoopView
	{
	public:
		CoreLoop() = default;
		CoreLoop(const CoreLoop&) = delete;
		CoreLoop& operator=(const CoreLoop&) = delete;
		~CoreLoop() override = default;

		R3::UniTask<TResult> RunAsync(AppContext& app, R3::CancellationToken cancellationToken)
		{
			co_await app.scenes.ShowLoadingAsync(cancellationToken); // covered (no-op if it already is)

			SceneContext scene{ app };
			m_scene = &scene;
			SceneLoader::OpenScene open{ app.scenes, scene, *this };
			Construct(scene); // C#: scope.Container.Inject(this)

			// Waits inside the scene also end when the scene disappears.
			const auto linked = R3::CancellationTokenSource::CreateLinkedTokenSource(cancellationToken, scene.Token());
			co_await PrepareAsync(linked.Token());               // behind the loading screen
			co_await app.scenes.HideLoadingAsync(linked.Token()); // uncovered only after preparing
			TResult result = co_await OnRunAsync(linked.Token());

			co_await app.scenes.ShowLoadingAsync(cancellationToken); // cover before the scene goes away
			m_scene = nullptr;
			co_return result;
		} // scene (and all its services) destroyed here, under the cover

		// Draws the scene's world under its UI (optional).
		void Draw() const override {}

	protected:
		// The scene's services, once RunAsync started.
		SceneContext& Scene() const { return *m_scene; }

		// Called once after the SceneContext is made (C#: [Inject] Construct).
		virtual void Construct(SceneContext&) {}

		// Preparation behind the loading screen (scene UI, BGM, preload popups / SFX, data ...). The cover lifts after it.
		virtual R3::UniTask<> PrepareAsync(R3::CancellationToken) { return R3::UniTask<>::CompletedTask; }

		// The scene's flow once visible. Returns where to go next; MetaGame runs that core loop.
		virtual R3::UniTask<TResult> OnRunAsync(R3::CancellationToken cancellationToken) = 0;

	private:
		SceneContext* m_scene = nullptr;
	};
}
