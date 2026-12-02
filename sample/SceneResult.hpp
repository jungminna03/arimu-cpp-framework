#pragma once

namespace Sample
{
	// What a core loop returns when it ends: "where to go next". MetaGame runs that core loop.
	// Adding a scene: one value here + one line in MetaGame::RunAsync's switch.
	enum class SceneResult
	{
		Title,
		Ingame,
		Quit,
	};
}
