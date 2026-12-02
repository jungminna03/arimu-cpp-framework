#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	// A minimal clickable button (the uGUI Button of exe-unity-framework).
	// Call Update() from the owning UI's Update() (so only the top-most UI reacts) and Draw() from its Draw().
	class UIButton
	{
	public:
		UIButton() = default;
		UIButton(const RectF& rect, const String& label)
			: m_rect{ rect }, m_label{ label } {}

		void Update();
		void Draw() const;

		// C#: button.OnClickAsObservable()
		R3::Observable<R3::Unit> OnClickAsObservable() const { return m_clicked.AsObservable(); }

		const RectF& Rect() const noexcept { return m_rect; }
		void Rect(const RectF& rect) { m_rect = rect; }
		const String& Label() const noexcept { return m_label; }
		void Label(const String& label) { m_label = label; }

	private:
		RectF m_rect{ 0, 0, 200, 56 };
		String m_label;
		R3::Subject<R3::Unit> m_clicked;
	};
}
