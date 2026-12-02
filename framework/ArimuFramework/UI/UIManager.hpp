#pragma once

#include "ArimuFramework/UI/UIBase.hpp"
#include "ArimuFramework/UI/UISortingOrder.hpp"

namespace ArimuFramework
{
	// One per scene (SceneContext). Makes UIs with the scene's services (Construct), draws them, and routes Update
	// to the top-most one.
	//   - Scene UI: one per scene. SetSceneUIAsync<T>() replaces the current one.
	//   - Popups: a stack + a pool per type. Handle = sorting order (PopupStart, +1 each), the last opened is on top.
	// Everything is destroyed with the scene.
	class UIManager
	{
	public:
		explicit UIManager(SceneContext& scene);
		UIManager(const UIManager&) = delete;
		UIManager& operator=(const UIManager&) = delete;
		~UIManager();

		// ---- Scene UI (one per scene) ----

		// Creates T (Construct -> OnOpen) and replaces the current scene UI. Returns it (owned by the manager).
		template <class T>
		R3::UniTask<T*> SetSceneUIAsync(R3::CancellationToken cancellationToken = {});

		UIScene* SceneUI() const noexcept { return m_sceneUI.get(); }

		// ---- Popups (stack) ----

		// Creates popups ahead of time so that PopupUIAsync opens them in the same frame.
		template <class... T>
		R3::UniTask<> PreloadPopupsAsync(R3::CancellationToken cancellationToken = {});

		// Opens a T on top (from the pool, or newly created). Returns its handle (= sorting order).
		template <class T>
		R3::UniTask<int> PopupUIAsync(R3::CancellationToken cancellationToken = {});

		// The open popup with that handle (nullptr if closed / unknown / another type).
		UIPopup* GetUI(int handle) const;

		template <class T>
		T* GetUI(int handle) const { return dynamic_cast<T*>(GetUI(handle)); }

		// Closes the top-most popup. false if none is open (handy for "back").
		bool Close();

		// Closes that popup. false if already closed / unknown.
		bool Close(int handle);

		void CloseAll();

		int Count() const noexcept { return static_cast<int>(m_stack.size()); }

		// Called by the framework every frame.
		void Update();
		void Draw() const;

	private:
		struct Entry
		{
			int handle;
			std::type_index type;
			UIPopup* popup;
		};

		UIPopup* Spawn(std::type_index type, const std::function<std::unique_ptr<UIPopup>()>& create);
		int Open(std::type_index type, UIPopup* popup);
		void CloseAt(std::size_t index);
		int NextHandle();

		SceneContext& m_scene;
		std::unique_ptr<UIScene> m_sceneUI;
		std::vector<std::unique_ptr<UIPopup>> m_popups; // every popup ever created in this scene
		std::vector<Entry> m_stack;                     // open popups, last = top
		std::unordered_map<std::type_index, std::vector<UIPopup*>> m_pool;
		int m_lastHandle = UISortingOrder::PopupStart - 1;
		R3::DisposableBag m_bag;
	};

	template <class T>
	R3::UniTask<T*> UIManager::SetSceneUIAsync(R3::CancellationToken cancellationToken)
	{
		static_assert(std::is_base_of_v<UIScene, T>, "T must derive from UIScene");
		cancellationToken.ThrowIfCancellationRequested();
		auto ui = std::make_unique<T>();
		T* raw = ui.get();
		raw->Construct(m_scene);
		if (m_sceneUI)
		{
			m_sceneUI->OnClose();
			m_sceneUI->ClearWhileOpen();
		}
		m_sceneUI = std::move(ui);
		raw->OnOpen();
		co_return raw;
	}

	template <class... T>
	R3::UniTask<> UIManager::PreloadPopupsAsync(R3::CancellationToken cancellationToken)
	{
		cancellationToken.ThrowIfCancellationRequested();
		(([this] {
			static_assert(std::is_base_of_v<UIPopup, T>, "T must derive from UIPopup");
			const std::type_index type = typeid(T);
			auto& pool = m_pool[type];
			auto popup = std::make_unique<T>();
			popup->Construct(m_scene);
			pool.push_back(popup.get());
			m_popups.push_back(std::move(popup));
		}()), ...);
		co_return;
	}

	template <class T>
	R3::UniTask<int> UIManager::PopupUIAsync(R3::CancellationToken cancellationToken)
	{
		static_assert(std::is_base_of_v<UIPopup, T>, "T must derive from UIPopup");
		cancellationToken.ThrowIfCancellationRequested();
		const std::type_index type = typeid(T);
		UIPopup* popup = Spawn(type, [] { return std::make_unique<T>(); });
		co_return Open(type, popup);
	}
}
