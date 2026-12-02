#include "ArimuFramework/Sound/SoundManager.hpp"
#include "ArimuFramework/Resource/ResourceManager.hpp"

namespace ArimuFramework
{
	SoundManager::SoundManager(ResourceManager& resources)
		: m_resources{ resources }
	{
	}

	SoundManager::~SoundManager()
	{
		m_sceneEnd.Cancel();
		StopAllSfx();
		StopBgm();
	}

	R3::UniTask<bool> SoundManager::PlayBgmAsync(String key, R3::CancellationToken cancellationToken)
	{
		const int request = ++m_bgmRequest;
		const String name = ResourceManager::NormalizeKey(key, BgmFolder);
		if (name.isEmpty())
		{
			Logger << U"[SoundManager] key is empty";
			co_return false;
		}
		const Audio clip = co_await m_resources.LoadAsync<Audio>(BgmFolder + name, cancellationToken);
		if (!clip || request != m_bgmRequest)
		{
			co_return false;
		}
		if (m_bgm == clip && m_bgm.isPlaying())
		{
			co_return true;
		}
		if (m_bgm)
		{
			m_bgm.stop();
		}
		m_bgm = clip;
		m_bgm.setLoop(true);
		m_bgm.play();
		co_return true;
	}

	void SoundManager::StopBgm()
	{
		++m_bgmRequest; // drop a BGM that is still loading
		if (m_bgm)
		{
			m_bgm.stop();
		}
		m_bgm = Audio{};
	}

	R3::UniTask<> SoundManager::PreloadSfxAsync(R3::CancellationToken cancellationToken, Array<String> keys)
	{
		for (String& key : keys)
		{
			key = SfxFolder + ResourceManager::NormalizeKey(key, SfxFolder);
		}
		co_await m_resources.PreloadAsync<Audio>(cancellationToken, std::move(keys));
	}

	int SoundManager::PlaySfx(String key)
	{
		const String name = ResourceManager::NormalizeKey(key, SfxFolder);
		if (name.isEmpty())
		{
			Logger << U"[SoundManager] key is empty";
			return 0;
		}
		const int handle = ++m_lastHandle;
		Audio clip;
		if (m_resources.TryGet<Audio>(SfxFolder + name, clip))
		{
			Play(clip, handle);
			return handle;
		}
#if SIV3D_BUILD(DEBUG)
		Logger << U"[SoundManager] SFX not preloaded: {} -> plays late. Preload it in PrepareAsync with PreloadSfxAsync"_fmt(name);
#endif
		m_pendingSfx.insert(handle);
		PlayWhenLoadedAsync(SfxFolder + name, handle).Forget();
		return handle;
	}

	bool SoundManager::StopSfx(int handle)
	{
		if (handle == 0)
		{
			return false;
		}
		if (m_pendingSfx.erase(handle) != 0)
		{
			return true;
		}
		if (auto it = m_playing.find(handle); it != m_playing.end())
		{
			it->second.stopAllShots();
			m_playing.erase(it);
			return true;
		}
		return false;
	}

	void SoundManager::StopAllSfx()
	{
		m_pendingSfx.clear();
		for (auto& [handle, clip] : m_playing)
		{
			clip.stopAllShots();
		}
		m_playing.clear();
	}

	R3::UniTask<> SoundManager::PlayWhenLoadedAsync(String path, int handle)
	{
		Audio clip;
		try
		{
			clip = co_await m_resources.LoadAsync<Audio>(path, m_sceneEnd.Token());
		}
		catch (const R3::OperationCanceledException&)
		{
			co_return; // the scene ended: this SoundManager is gone, touch nothing
		}
		if (m_pendingSfx.erase(handle) == 0 || !clip)
		{
			co_return; // StopSfx came first, or missing
		}
		Play(clip, handle);
	}

	void SoundManager::Play(const Audio& clip, int handle)
	{
		// Forget finished handles so the table does not grow.
		for (auto it = m_playing.begin(); it != m_playing.end();)
		{
			it = it->second.isActive() ? std::next(it) : m_playing.erase(it);
		}
		clip.playOneShot();
		m_playing.emplace(handle, clip);
	}
}
