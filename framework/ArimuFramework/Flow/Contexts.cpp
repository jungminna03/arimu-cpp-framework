#include "ArimuFramework/Flow/AppContext.hpp"
#include "ArimuFramework/Flow/SceneContext.hpp"

namespace ArimuFramework
{
	AppContext::AppContext()
		: scenes{ loading }
	{
	}

	AppContext::~AppContext() = default;

	void AppContext::UpdateFrame()
	{
		if (SceneContext* scene = scenes.CurrentScene(); scene && !loading.IsShown())
		{
			scene->ui.Update(); // input goes to the top-most UI; nothing while covered
		}
	}

	void AppContext::DrawFrame() const
	{
		if (const ICoreLoopView* loop = scenes.CurrentLoop())
		{
			loop->Draw();
		}
		if (const SceneContext* scene = scenes.CurrentScene())
		{
			scene->ui.Draw();
		}
		loading.Draw();
	}

	SceneContext::SceneContext(AppContext& appContext)
		: app{ appContext }
		, resources{}
		, sound{ resources }
		, input{ appContext.inputBindings, appContext.inputSimulator }
		, ui{ *this }
	{
	}

	SceneContext::~SceneContext()
	{
		m_lifetime.Cancel(); // first: anything still waiting inside the scene ends as canceled
	}
}
