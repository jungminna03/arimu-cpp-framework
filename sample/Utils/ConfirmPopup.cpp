#include "Utils/ConfirmPopup.hpp"

namespace Sample
{
	void ConfirmPopup::Construct(ArimuFramework::SceneContext& scene)
	{
		m_input = &scene.input;
		m_sound = &scene.sound;
	}

	R3::UniTask<bool> ConfirmPopup::AskAsync(String message, R3::CancellationToken cancellationToken)
	{
		m_message = std::move(message);
		m_sound->PlaySfx(U"PopupOpen");

		bool answer = false;
		try
		{
			// Two buttons + two keys: the first answer wins (FirstAsync drops the other subscriptions).
			answer = co_await R3::Observable<>::Merge(
				m_yes.OnClickAsObservable().Select([](R3::Unit) { return true; }),
				m_input->Submit().Select([](R3::Unit) { return true; }),
				m_no.OnClickAsObservable().Select([](R3::Unit) { return false; }),
				m_input->Cancel().Select([](R3::Unit) { return false; })).FirstAsync(cancellationToken);
		}
		catch (...)
		{
			Close();
			throw;
		}
		Close();
		co_return answer;
	}

	void ConfirmPopup::Update()
	{
		m_yes.Update();
		m_no.Update();
	}

	void ConfirmPopup::Draw() const
	{
		m_panel.rounded(16).draw(ColorF{ 0.12, 0.13, 0.20 });
		m_panel.rounded(16).drawFrame(2, ColorF{ 0.7, 0.75, 1.0 });
		FontAsset(ArimuFramework::FrameworkFontName)(m_message).drawAt(30, m_panel.center().movedBy(0, -50), ColorF{ 1.0 });
		m_yes.Draw();
		m_no.Draw();
	}
}
