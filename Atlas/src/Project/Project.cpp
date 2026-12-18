#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Project/Project.h"

#include "Atlas/src/Project/ProjectSerializer.h"

namespace Atlas
{
	std::shared_ptr<Project> Project::New(const std::filesystem::path& path)
	{
		std::shared_ptr<Project> newProject = std::make_shared<Project>();
		newProject->m_ProjectDirectory    = path.parent_path();
		newProject->m_ProjectSolutionPath = path;
		s_ActiveProject = newProject;

		FileHelpers::CreateDirectoryIfNeeded(newProject->GetAssetDirectory ());
		FileHelpers::CreateDirectoryIfNeeded(newProject->GetScriptDirectory());

		return s_ActiveProject;
	}

	std::shared_ptr<Project> Project::Load(const std::filesystem::path& path)
	{
		std::shared_ptr<Project> project = std::make_shared<Project>();

		ProjectSerializer serializer(project);
		if (serializer.Deserialize(path))
		{
			project->m_ProjectDirectory    = path.parent_path();
			project->m_ProjectSolutionPath = path;
			s_ActiveProject = project;

			FileHelpers::CreateDirectoryIfNeeded(project->GetAssetDirectory ());
			FileHelpers::CreateDirectoryIfNeeded(project->GetScriptDirectory());

			return s_ActiveProject;
		}

		return nullptr;
	}

	bool Project::SaveActive()
	{
		if (s_ActiveProject == nullptr)
		{
			return false;
		}

		ProjectSerializer serializer(s_ActiveProject);
		if (serializer.Serialize(s_ActiveProject->m_ProjectSolutionPath))
		{
			return true;
		}

		return false;
	}

}