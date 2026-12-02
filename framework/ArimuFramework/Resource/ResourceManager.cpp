#include "ArimuFramework/Resource/ResourceManager.hpp"

namespace ArimuFramework
{
	namespace
	{
		const Array<String> TextureExtensions{ U".png", U".jpg", U".jpeg", U".bmp", U".webp", U".gif" };
		const Array<String> AudioExtensions{ U".ogg", U".wav", U".mp3", U".flac", U".m4a" };
	}

	ResourceManager::ResourceManager() = default;

	ResourceManager::~ResourceManager()
	{
		m_disposed = true;
		m_sceneEnd.Cancel(); // waiting loads end as canceled
		m_textures.loaded.clear();
		m_audios.loaded.clear();
	}

	String ResourceManager::NormalizeKey(StringView key, StringView root)
	{
		String result{ key };
		result.trim();
		result.replace(U'\\', U'/');
		for (const auto* extensions : { &TextureExtensions, &AudioExtensions })
		{
			for (const String& extension : *extensions)
			{
				if (result.lowercased().ends_with(extension))
				{
					result.resize(result.size() - extension.size());
				}
			}
		}
		// Strip everything up to the root folder (only at folder boundaries).
		const String rootFolder = root.isEmpty() ? RootFolder : String{ root };
		const String lowered = result.lowercased();
		const String loweredRoot = rootFolder.lowercased();
		for (std::size_t i = lowered.indexOf(loweredRoot); i != String::npos; i = lowered.indexOf(loweredRoot, i + 1))
		{
			if (i == 0 || result[i - 1] == U'/')
			{
				result = result.substr(i + rootFolder.size());
				break;
			}
		}
		while (result.starts_with(U'/'))
		{
			result.pop_front();
		}
		while (result.ends_with(U'/'))
		{
			result.pop_back();
		}
		return result;
	}

	Optional<FilePath> ResourceManager::FindFile(StringView key, const Array<String>& extensions)
	{
		for (const String& extension : extensions)
		{
			const FilePath path = RootFolder + key + extension;
			if (FileSystem::Exists(path))
			{
				return path;
			}
		}
		return none;
	}

	void ResourceManager::LogMissing(StringView key, StringView kind)
	{
		const String path = RootFolder + key;
		const FilePath folder = FileSystem::ParentPath(path);
		Array<String> names;
		if (FileSystem::IsDirectory(folder))
		{
			for (const FilePath& file : FileSystem::DirectoryContents(folder, Recursive::No))
			{
				names << FileSystem::BaseName(file);
			}
		}
		Logger << U"[ResourceManager] missing {}: {} (in that folder: {})"_fmt(kind, path, names.join(U", ", U"", U""));
	}

	template <>
	R3::UniTask<Texture> ResourceManager::LoadFromBackendAsync<Texture>(String key, R3::CancellationToken cancellationToken)
	{
		const Optional<FilePath> path = FindFile(key, TextureExtensions);
		if (!path)
		{
			LogMissing(key, U"Texture");
			co_return Texture{};
		}
		// Decode off the main thread, create the GPU texture on the main thread.
		auto decoding = std::make_shared<AsyncTask<Image>>(Async([file = *path] { return Image{ file }; }));
		co_await R3::UniTask<>::WaitUntil([decoding] { return decoding->isReady(); }, cancellationToken);
		co_return Texture{ decoding->get() };
	}

	template <>
	R3::UniTask<Audio> ResourceManager::LoadFromBackendAsync<Audio>(String key, R3::CancellationToken cancellationToken)
	{
		const Optional<FilePath> path = FindFile(key, AudioExtensions);
		if (!path)
		{
			LogMissing(key, U"Audio");
			co_return Audio{};
		}
		auto decoding = std::make_shared<AsyncTask<Wave>>(Async([file = *path] { return Wave{ file }; }));
		co_await R3::UniTask<>::WaitUntil([decoding] { return decoding->isReady(); }, cancellationToken);
		co_return Audio{ decoding->get() };
	}
}
