#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Utils/PlatformUtils.h"

namespace Atlas
{
	struct ProjectConfig
	{
		std::string Name = "Untitled Project";

		std::filesystem::path StartScene;

		std::filesystem::path AssetDirectory   = "Assets";
		std::filesystem::path ScriptsDirectory = "Scripts";
	};

	class Project
	{
	public:
		static std::filesystem::path GetProjectDirectory()
		{
			if (!s_ActiveProject)
			{
				return {};
			}

			return s_ActiveProject->m_ProjectDirectory;
		}

		static std::filesystem::path GetAssetDirectory()
		{
			if (!s_ActiveProject)
			{
				return {};
			}

			return GetProjectDirectory() / s_ActiveProject->m_Config.AssetDirectory;
		}

		static std::filesystem::path GetScriptsDirectory()
		{
			if (!s_ActiveProject)
			{
				return {};
			}

			return GetProjectDirectory() / s_ActiveProject->m_Config.ScriptsDirectory;
		}

		// TODO: move to asset manager when we have one
		static std::filesystem::path GetAssetPathFromLocalPath(const std::filesystem::path& localPath)
		{
			return GetAssetDirectory() / localPath;
		}

		static std::filesystem::path GetScriptCSProjPath()
		{
			return GetScriptsDirectory() / (s_ActiveProject->m_ProjectSolutionPath.stem().string() + ".csproj");
		}

		static std::filesystem::path GetScriptAssemblyPath()
		{
			#ifdef _DEBUG
				constexpr const char* configuration = "Debug";
			#else
				constexpr const char* configuration = "Release";
			#endif

			return GetScriptsDirectory() / "Binaries" /
				configuration / (s_ActiveProject->m_ProjectSolutionPath.stem().string() + ".dll");
		}

		ProjectConfig& GetConfig() { return m_Config; }

		static std::shared_ptr<Project> GetActive() { return s_ActiveProject; }

		static std::shared_ptr<Project> New (const std::filesystem::path& path);
		static std::shared_ptr<Project> Load(const std::filesystem::path& path);
		static bool SaveActive();

	private:
		bool EnsureScriptCSProj();

		ProjectConfig m_Config;
		std::filesystem::path m_ProjectSolutionPath;
		std::filesystem::path m_ProjectDirectory;

		inline static std::shared_ptr<Project> s_ActiveProject;
	};

}