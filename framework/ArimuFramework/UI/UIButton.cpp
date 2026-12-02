#include "ArimuFramework/UI/UIButton.hpp"
#include "ArimuFramework/UI/LoadingScreen.hpp"

namespace ArimuFramework
{
	void UIButton::Update()
	{
		if (m_rect.mouseOver())
		{
			Cursor::RequestStyle(CursorStyle::Hand);
		}
		if (m_rect.leftClicked())
		{
			m_clicked.OnNext(R3::Unit::Default);
		}
	}

	void UIButton::Draw() const
	{
		const bool hovered = m_rect.mouseOver();
		m_rect.rounded(10).draw(hovered ? ColorF{ 0.30, 0.42, 0.70 } : ColorF{ 0.20, 0.26, 0.42 });
		m_rect.rounded(10).drawFrame(2, ColorF{ 0.85, 0.88, 1.0 });
		FontAsset(FrameworkFontName)(m_label).drawAt(26, m_rect.center(), ColorF{ 1.0 });
	}
}
