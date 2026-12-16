#pragma once

#include <filesystem>

namespace Atlas::AssetUtils
{
	inline std::filesystem::path ResolveEditorAssetPath(const std::filesystem::path& path)
	{
		std::filesystem::path assetDir;

#ifdef EDITOR_ASSET_DIR
		assetDir = std::filesystem::path{ EDITOR_ASSET_DIR };
#else
		assetDir = std::filesystem::path{ "assets" };
#endif

		return assetDir / path;
	}
}