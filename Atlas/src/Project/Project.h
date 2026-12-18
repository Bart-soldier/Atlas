#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Utils/PlatformUtils.h"

namespace Atlas
{
	struct ProjectConfig
	{
		std::string Name = "Untitled Project";

		std::filesystem::path StartScene;

		std::filesystem::path AssetDirectory  = "Assets";
		std::filesystem::path ScriptDirectory = "Scripts";
	};

	class Project
	{
	public:
		static std::filesystem::path GetProjectDirectory()
		{
			return s_ActiveProject == nullptr ? std::filesystem::path() : s_ActiveProject->m_ProjectDirectory;
		}

		static std::filesystem::path GetAssetDirectory()
		{
			return s_ActiveProject == nullptr ? std::filesystem::path() : GetProjectDirectory() / s_ActiveProject->m_Config.AssetDirectory;
		}

		static std::filesystem::path GetScriptDirectory()
		{
			return s_ActiveProject == nullptr ? std::filesystem::path() : GetProjectDirectory() / s_ActiveProject->m_Config.ScriptDirectory;
		}

		// TODO: move to asset manager when we have one
		static std::filesystem::path GetAssetFileSystemPath(const std::filesystem::path& path)
		{
			return GetAssetDirectory() / path;
		}

		static std::filesystem::path GetScriptFileSystemPath(const std::filesystem::path& path)
		{
			return GetScriptDirectory() / path;
		}

		ProjectConfig& GetConfig() { return m_Config; }

		static std::shared_ptr<Project> GetActive() { return s_ActiveProject; }

		static std::shared_ptr<Project> New (const std::filesystem::path& path);
		static std::shared_ptr<Project> Load(const std::filesystem::path& path);
		static bool SaveActive();

	private:
		ProjectConfig m_Config;
		std::filesystem::path m_ProjectSolutionPath;
		std::filesystem::path m_ProjectDirectory;

		inline static std::shared_ptr<Project> s_ActiveProject;
	};

}