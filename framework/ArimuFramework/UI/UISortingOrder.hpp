#pragma once

namespace ArimuFramework
{
	// Draw order in one place: scene UI < popups < loading screen.
	namespace UISortingOrder
	{
		inline constexpr int Scene = 0;
		inline constexpr int PopupStart = 100; // popup handle = sorting order, +1 per popup
		inline constexpr int Loading = 32767;
		inline constexpr int PopupMax = Loading - 1;
	}
}
