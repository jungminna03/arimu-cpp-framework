#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	enum class InputAction
	{
		Submit,
		Cancel,
		Pause,
	};

	// Key assignment for every scene (the project-wide input actions of exe-unity-framework). Lives in AppContext.
	struct InputBindings
	{
		InputGroup submit = KeyEnter | KeySpace;  // + gamepad A
		InputGroup cancel = KeyEscape;            // + gamepad B
		InputGroup pause = KeyEscape;             // + gamepad Start
	};

	// Presses queued by code (autoplay / tests). Consumed by the InputManager of the current scene on the next frame.
	class InputSimulator
	{
	public:
		void Press(InputAction action) { m_pending.push_back(action); }
		Array<InputAction> TakePending() { return std::exchange(m_pending, {}); }

	private:
		Array<InputAction> m_pending;
	};

	// One per scene (SceneContext). Turns each input action into an R3 stream (Observable<Unit>) that ticks once when pressed.
	//
	// Use R3 as usual:
	//   co_await input.Pause().FirstAsync(ct);                                  // wait once
	//   co_await R3::Observable<>::Merge(input.Submit().Select(...),
	//                                    input.Cancel().Select(...)).FirstAsync(ct); // the first of several
	//   input.Cancel().Subscribe(...).AddTo(WhileOpen);                         // every time
	//
	// Guarantees (the caller does not need to care):
	//   1. A press in the frame you subscribed is ignored -> one key press is never handled twice
	//      (Esc that opened a popup does not close it in the same frame).
	//   2. When the scene ends, every stream completes with OperationCanceledException -> leftover subscriptions are released,
	//      and awaiting FirstAsync ends as canceled.
	//   3. An exception in one subscriber does not stop the others (R3 OnErrorResume).
	class InputManager
	{
	public:
		InputManager(const InputBindings& bindings, InputSimulator& simulator);
		InputManager(const InputManager&) = delete;
		InputManager& operator=(const InputManager&) = delete;
		~InputManager();

		R3::Observable<R3::Unit> Submit() const { return m_submitStream; } // Enter / Space, pad A
		R3::Observable<R3::Unit> Cancel() const { return m_cancelStream; } // Esc, pad B
		R3::Observable<R3::Unit> Pause() const { return m_pauseStream; }   // Esc, pad Start

	private:
		void Poll();
		static R3::Observable<R3::Unit> IgnoreSubscribeFrame(const R3::Subject<R3::Unit>& subject);

		const InputBindings& m_bindings;
		InputSimulator& m_simulator;
		R3::Subject<R3::Unit> m_submit;
		R3::Subject<R3::Unit> m_cancel;
		R3::Subject<R3::Unit> m_pause;
		R3::Observable<R3::Unit> m_submitStream;
		R3::Observable<R3::Unit> m_cancelStream;
		R3::Observable<R3::Unit> m_pauseStream;
		R3::DisposableBag m_bag;
	};
}
