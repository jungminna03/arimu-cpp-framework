#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	class ResourceManager;

	// One per scene (SceneContext).
	//   BGM: one at a time, looped. Playing another one stops the previous one (like the scene UI).
	//   SFX: many at once. PlaySfx returns a handle at once; StopSfx(handle) stops it (and its other shots of the same clip).
	// Clips come from ResourceManager: preload this scene's SFX in PrepareAsync with PreloadSfxAsync so they play instantly.
	// Everything stops when the scene ends.
	class SoundManager
	{
	public:
		inline static String BgmFolder = U"sounds/bgm/";
		inline static String SfxFolder = U"sounds/sfx/";

		explicit SoundManager(ResourceManager& resources);
		SoundManager(const SoundManager&) = delete;
		SoundManager& operator=(const SoundManager&) = delete;
		~SoundManager();

		// Plays BGM when loaded. Does not restart the same clip. false if a newer request / StopBgm came first, or it is missing.
		R3::UniTask<bool> PlayBgmAsync(String key, R3::CancellationToken cancellationToken = {});
		void StopBgm();

		R3::UniTask<> PreloadSfxAsync(R3::CancellationToken cancellationToken, Array<String> keys);

		// Plays at once if preloaded, otherwise after loading (StopSfx before that cancels it). 0 if the key is empty.
		int PlaySfx(String key);
		bool StopSfx(int handle);
		void StopAllSfx();

	private:
		R3::UniTask<> PlayWhenLoadedAsync(String path, int handle);
		void Play(const Audio& clip, int handle);

		ResourceManager& m_resources;
		Audio m_bgm;
		int m_bgmRequest = 0;
		int m_lastHandle = 0;
		HashSet<int> m_pendingSfx;
		HashTable<int, Audio> m_playing; // handle -> clip (for StopSfx)
		R3::CancellationTokenSource m_sceneEnd;
	};
}
