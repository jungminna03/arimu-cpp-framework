#pragma once

#include "ArimuFramework/Common.hpp"

namespace ArimuFramework
{
	// One per scene (SceneContext). Loads assets and caches them.
	// Key = path under App/resources without extension (e.g. "sounds/bgm/Title"). Extensions, "App/resources/" and
	// backslashes are cleaned up for you.
	//
	// - A cached asset returns in the same frame. Requesting the same key twice loads it once and both wait for it.
	//   One waiter canceling does not stop the load for the others.
	// - A missing asset logs an error (with the names that are in that folder) and returns an empty asset. No exception.
	// - When the scene ends, the cache is released and waiting loads end as canceled (OperationCanceledException).
	//
	// Supported types: Texture, Audio. The backend (file decoding) is only LoadFromBackendAsync — swap it for an archive later.
	class ResourceManager
	{
	public:
		inline static String RootFolder = U"resources/";

		ResourceManager();
		ResourceManager(const ResourceManager&) = delete;
		ResourceManager& operator=(const ResourceManager&) = delete;
		~ResourceManager();

		// Loads `key` (from the cache if already loaded). An empty asset if missing.
		template <class T>
		R3::UniTask<T> LoadAsync(String key, R3::CancellationToken cancellationToken = {});

		// Only what is already loaded (does not load).
		template <class T>
		bool TryGet(StringView key, T& asset) const;

		// Loads several at once into the cache. Already loaded ones are skipped.
		template <class T>
		R3::UniTask<> PreloadAsync(R3::CancellationToken cancellationToken, Array<String> keys);

		// Cleans a key. With root, keeps only the part under it ("sounds/sfx/" + "Click.wav" -> "Click").
		static String NormalizeKey(StringView key, StringView root = U"");

	private:
		template <class T>
		struct Cache
		{
			HashTable<String, T> loaded;
			HashTable<String, R3::UniTask<T>> loading; // same key: wait for the same load
		};

		template <class T>
		Cache<T>& CacheOf() const;

		template <class T>
		R3::UniTask<T> LoadAndCacheAsync(String key);

		template <class T>
		static R3::UniTask<T> LoadFromBackendAsync(String key, R3::CancellationToken cancellationToken);

		static Optional<FilePath> FindFile(StringView key, const Array<String>& extensions);
		static void LogMissing(StringView key, StringView kind);

		mutable Cache<Texture> m_textures;
		mutable Cache<Audio> m_audios;
		R3::CancellationTokenSource m_sceneEnd;
		bool m_disposed = false;
	};

	// The backend (ResourceManager.cpp).
	template <>
	R3::UniTask<Texture> ResourceManager::LoadFromBackendAsync<Texture>(String key, R3::CancellationToken cancellationToken);
	template <>
	R3::UniTask<Audio> ResourceManager::LoadFromBackendAsync<Audio>(String key, R3::CancellationToken cancellationToken);

	template <class T>
	ResourceManager::Cache<T>& ResourceManager::CacheOf() const
	{
		if constexpr (std::is_same_v<T, Texture>)
		{
			return m_textures;
		}
		else
		{
			static_assert(std::is_same_v<T, Audio>, "ResourceManager supports Texture and Audio");
			return m_audios;
		}
	}

	template <class T>
	R3::UniTask<T> ResourceManager::LoadAsync(String key, R3::CancellationToken cancellationToken)
	{
		if (m_disposed)
		{
			throw R3::OperationCanceledException{ "The scene ended, so nothing is loaded any more." };
		}
		key = NormalizeKey(key);
		if (key.isEmpty())
		{
			Logger << U"[ResourceManager] key is empty";
			co_return T{};
		}
		Cache<T>& cache = CacheOf<T>();
		if (auto it = cache.loaded.find(key); it != cache.loaded.end())
		{
			co_return it->second;
		}
		auto loading = cache.loading.find(key);
		if (loading == cache.loading.end())
		{
			loading = cache.loading.emplace(key, LoadAndCacheAsync<T>(key)).first;
		}
		// Only this call is canceled; the load itself goes on for the other waiters.
		auto linked = R3::CancellationTokenSource::CreateLinkedTokenSource(cancellationToken, m_sceneEnd.Token());
		co_return co_await loading->second.AttachExternalCancellation(linked.Token());
	}

	template <class T>
	bool ResourceManager::TryGet(StringView key, T& asset) const
	{
		const Cache<T>& cache = CacheOf<T>();
		if (auto it = cache.loaded.find(NormalizeKey(key)); it != cache.loaded.end())
		{
			asset = it->second;
			return true;
		}
		return false;
	}

	template <class T>
	R3::UniTask<> ResourceManager::PreloadAsync(R3::CancellationToken cancellationToken, Array<String> keys)
	{
		std::vector<R3::UniTask<>> loads;
		for (const String& key : keys)
		{
			loads.push_back(LoadAsync<T>(key, cancellationToken).AsUniTask());
		}
		co_await R3::UniTask<>::WhenAll(std::move(loads));
	}

	template <class T>
	R3::UniTask<T> ResourceManager::LoadAndCacheAsync(String key)
	{
		T asset{};
		try
		{
			asset = co_await LoadFromBackendAsync<T>(key, m_sceneEnd.Token());
		}
		catch (...)
		{
			CacheOf<T>().loading.erase(key);
			throw;
		}
		CacheOf<T>().loading.erase(key);
		if (asset && !m_disposed)
		{
			CacheOf<T>().loaded.emplace(key, asset);
		}
		co_return asset;
	}
}
