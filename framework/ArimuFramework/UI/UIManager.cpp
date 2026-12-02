#include "ArimuFramework/UI/UIManager.hpp"

namespace ArimuFramework
{
	void UIPopup::Close()
	{
		if (m_owner)
		{
			m_owner->Close(m_handle);
		}
	}

	UIManager::UIManager(SceneContext& scene)
		: m_scene{ scene }
	{
	}

	UIManager::~UIManager()
	{
		CloseAll();
		if (m_sceneUI)
		{
			m_sceneUI->OnClose();
			m_sceneUI->ClearWhileOpen();
		}
	}

	UIPopup* UIManager::GetUI(int handle) const
	{
		for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
		{
			if (it->handle == handle)
			{
				return it->popup;
			}
		}
		return nullptr;
	}

	bool UIManager::Close()
	{
		if (m_stack.empty())
		{
			return false;
		}
		CloseAt(m_stack.size() - 1);
		return true;
	}

	bool UIManager::Close(int handle)
	{
		for (std::size_t i = m_stack.size(); i-- > 0;)
		{
			if (m_stack[i].handle == handle)
			{
				CloseAt(i);
				return true;
			}
		}
		return false;
	}

	void UIManager::CloseAll()
	{
		while (!m_stack.empty())
		{
			CloseAt(m_stack.size() - 1);
		}
	}

	void UIManager::Update()
	{
		if (!m_stack.empty())
		{
			m_stack.back().popup->Update();
		}
		else if (m_sceneUI)
		{
			m_sceneUI->Update();
		}
	}

	void UIManager::Draw() const
	{
		if (m_sceneUI)
		{
			m_sceneUI->Draw();
		}
		for (const Entry& entry : m_stack)
		{
			// Dim what is under each popup.
			Scene::Rect().draw(ColorF{ 0.0, 0.35 });
			entry.popup->Draw();
		}
	}

	UIPopup* UIManager::Spawn(std::type_index type, const std::function<std::unique_ptr<UIPopup>()>& create)
	{
		auto& pool = m_pool[type];
		if (!pool.empty())
		{
			UIPopup* pooled = pool.back();
			pool.pop_back();
			return pooled;
		}
		auto popup = create();
		popup->Construct(m_scene); // injected once at creation (reused only inside this scene)
		UIPopup* raw = popup.get();
		m_popups.push_back(std::move(popup));
		return raw;
	}

	int UIManager::Open(std::type_index type, UIPopup* popup)
	{
		const int handle = NextHandle();
		popup->m_owner = this;
		popup->m_handle = handle;
		m_stack.push_back({ handle, type, popup });
		popup->OnOpen();
		return handle;
	}

	void UIManager::CloseAt(std::size_t index)
	{
		const Entry entry = m_stack[index];
		m_stack.erase(m_stack.begin() + static_cast<std::ptrdiff_t>(index)); // remove first: Close() inside OnClose is safe
		entry.popup->m_handle = 0;
		entry.popup->OnClose();
		entry.popup->ClearWhileOpen();
		m_pool[entry.type].push_back(entry.popup);
	}

	int UIManager::NextHandle()
	{
		// Rewind only when nothing is open (so handles never overlap the open ones).
		if (m_lastHandle >= UISortingOrder::PopupMax && m_stack.empty())
		{
			m_lastHandle = UISortingOrder::PopupStart - 1;
		}
		return ++m_lastHandle;
	}
}
