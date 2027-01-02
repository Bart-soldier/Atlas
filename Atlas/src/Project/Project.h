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
		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetProjectDirectory(std::shared_ptr<Project> project = nullptr)
		{
			if (project)
			{
				return project->m_ProjectDirectory;
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return s_ActiveProject->m_ProjectDirectory;
		}

		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetAssetDirectory(std::shared_ptr<Project> project = nullptr)
		{
			if (project)
			{
				return GetProjectDirectory(project) / project->m_Config.AssetDirectory;
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return GetProjectDirectory() / s_ActiveProject->m_Config.AssetDirectory;
		}

		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetScriptsDirectory(std::shared_ptr<Project> project = nullptr)
		{
			if (project)
			{
				return GetProjectDirectory(project) / project->m_Config.ScriptsDirectory;
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return GetProjectDirectory() / s_ActiveProject->m_Config.ScriptsDirectory;
		}

		// TODO: move to asset manager when we have one
		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetAssetPathFromLocalPath(const std::filesystem::path& localPath, std::shared_ptr<Project> project = nullptr)
		{
			if (project)
			{
				return GetAssetDirectory(project) / localPath;
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return GetAssetDirectory() / localPath;
		}

		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetScriptCSProjPath(std::shared_ptr<Project> project = nullptr)
		{
			if (project)
			{
				return GetScriptsDirectory(project) / (project->m_ProjectSolutionPath.stem().string() + ".csproj");
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return GetScriptsDirectory() / (s_ActiveProject->m_ProjectSolutionPath.stem().string() + ".csproj");
		}

		// Will use the active project if no project is specified as a parameter
		static std::filesystem::path GetScriptAssemblyPath(std::shared_ptr<Project> project = nullptr)
		{
			#ifdef _DEBUG
				constexpr const char* configuration = "Debug";
			#else
				constexpr const char* configuration = "Release";
			#endif

			if (project)
			{
				return GetScriptsDirectory(project) / "Binaries" /
					configuration / (project->m_ProjectSolutionPath.stem().string() + ".dll");
			}

			if (!s_ActiveProject)
			{
				return {};
			}

			return GetScriptsDirectory() / "Binaries" /
				configuration / (s_ActiveProject->m_ProjectSolutionPath.stem().string() + ".dll");
		}

		ProjectConfig& GetConfig() { return m_Config; }

		static std::shared_ptr<Project> GetActive() { return s_ActiveProject; }

		static std::shared_ptr<Project> New (const std::filesystem::path& path);
		static std::shared_ptr<Project> Load(const std::filesystem::path& path);
		static bool SaveActive();

	private:
		bool EnsureScriptCSProj(std::shared_ptr<Project> project);

		ProjectConfig m_Config;
		std::filesystem::path m_ProjectSolutionPath;
		std::filesystem::path m_ProjectDirectory;

		inline static std::shared_ptr<Project> s_ActiveProject;
	};

}