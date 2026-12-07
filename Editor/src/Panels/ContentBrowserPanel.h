#pragma once

#include "Atlas/src/Core/Base.h"

#include "Editor/src/Utils/ImGuiImage.h"

#include <filesystem>

namespace Atlas
{
	class ContentBrowserPanel
	{
	public:
		ContentBrowserPanel();

		void OnImGuiRender();

	private:
		std::shared_ptr<ImGuiImage> GetDirectoryEntryIcon(const std::filesystem::directory_entry& directoryEntry);

		std::filesystem::path m_BaseDirectory;
		std::filesystem::path m_CurrentDirectory;

		std::shared_ptr<ImGuiImage> m_AtlasIcon;
		std::shared_ptr<ImGuiImage> m_DirectoryIcon;
		std::shared_ptr<ImGuiImage> m_FileIcon;
		std::shared_ptr<ImGuiImage> m_ImageIcon;
	};
}