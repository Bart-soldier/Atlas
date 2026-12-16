#pragma once

#include <filesystem>

namespace Atlas::AssetUtils
{
	inline std::filesystem::path ResolveEngineAssetPath(const std::filesystem::path& path)
	{
		std::filesystem::path assetDir;

#ifdef ENGINE_ASSET_DIR
		assetDir = std::filesystem::path{ ENGINE_ASSET_DIR };
#else
		assetDir = std::filesystem::path{ "assets" };
#endif

		return assetDir / path;
	}
}