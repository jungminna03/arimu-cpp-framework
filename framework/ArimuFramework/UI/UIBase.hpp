#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	class UIManager;

	// The base of every UI. Owns the subscription lifetime "while this UI is open" (WhileOpen).
	//
	// Subscribe in OnOpen() and add .AddTo(WhileOpen) — popups are pooled, so OnOpen runs every time they open:
	//   void OnOpen() override
	//   {
	//       m_input->Cancel().Subscribe([this](R3::Unit) { Close(); }).AddTo(WhileOpen);
	//   }
	//
	// Life cycle (driven by UIManager):
	//   Construct(scene) once when created (C#: [Inject])  ->  OnOpen() (C#: OnEnable)  ->  Update() / Draw() every frame
	//   ->  OnClose() (C#: OnDisable), WhileOpen is cleared  ->  (popups) back to the pool, reopened later
	class UIBase
	{
	public:
		UIBase() = default;
		UIBase(const UIBase&) = delete;
		UIBase& operator=(const UIBase&) = delete;
		virtual ~UIBase() = default;

		// Called once after creation, with the scene's services (C#: [Inject] Construct).
		virtual void Construct(SceneContext&) {}

		// Every time it opens / closes.
		virtual void OnOpen() {}
		virtual void OnClose() {}

		// Every frame. Only the top-most UI (the last popup, or the scene UI when no popup is open) gets Update.
		virtual void Update() {}

		// Every frame, bottom to top.
		virtual void Draw() const {}

	protected:
		// Subscriptions that live while this UI is open. Cleared by the framework when it closes.
		R3::CompositeDisposable WhileOpen;

	private:
		friend class UIManager;
		void ClearWhileOpen() { WhileOpen.Clear(); }
	};

	// A scene UI: one per scene. UIManager::SetSceneUIAsync<T>() makes it.
	class UIScene : public UIBase
	{
	};

	// A popup: UIManager::PopupUIAsync<T>() opens it and returns its handle (= sorting order). Pooled per type.
	class UIPopup : public UIBase
	{
	public:
		// The handle of this opening (0 = closed).
		int Handle() const noexcept { return m_handle; }
		bool IsOpen() const noexcept { return m_handle != 0; }

		// Closes itself.
		void Close();

	private:
		friend class UIManager;
		UIManager* m_owner = nullptr;
		int m_handle = 0;
	};
}
