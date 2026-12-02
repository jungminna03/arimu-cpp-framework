#pragma once

#include <ArimuFramework/ArimuFramework.hpp>

namespace Sample
{
	// Yes / No popup. AskAsync asks and waits for the answer (Yes = true), then closes itself.
	// Yes: the Yes button / Submit (Enter, Space). No: the No button / Cancel (Esc).
	class ConfirmPopup final : public ArimuFramework::UIPopup
	{
	public:
		void Construct(ArimuFramework::SceneContext& scene) override;

		R3::UniTask<bool> AskAsync(String message, R3::CancellationToken cancellationToken);

		void Update() override;
		void Draw() const override;

	private:
		ArimuFramework::InputManager* m_input = nullptr;
		ArimuFramework::SoundManager* m_sound = nullptr;
		String m_message;
		RectF m_panel{ Arg::center = Vec2{ 640, 360 }, 560, 260 };
		ArimuFramework::UIButton m_yes{ RectF{ Arg::center = Vec2{ 540, 420 }, 160, 56 }, U"Yes" };
		ArimuFramework::UIButton m_no{ RectF{ Arg::center = Vec2{ 740, 420 }, 160, 56 }, U"No" };
	};
}
