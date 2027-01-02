#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Project/Project.h"

#include "Atlas/src/Project/ProjectSerializer.h"

namespace Atlas
{
	std::shared_ptr<Project> Project::New(const std::filesystem::path& path)
	{
		std::shared_ptr<Project> newProject = std::make_shared<Project>();
		newProject->m_ProjectDirectory    = std::filesystem::absolute(path).parent_path();
		newProject->m_ProjectSolutionPath = std::filesystem::absolute(path);
		newProject->m_Config.Name         = path.stem().string();

		FileHelpers::CreateDirectoryIfNeeded(GetAssetDirectory  (newProject));
		FileHelpers::CreateDirectoryIfNeeded(GetScriptsDirectory(newProject));

		if (!newProject->EnsureScriptCSProj(newProject))
		{
			ATLAS_CORE_ERROR("Unable to create new project {}", path.stem().string());
			return nullptr;
		}

		s_ActiveProject = newProject;
		return s_ActiveProject;
	}

	std::shared_ptr<Project> Project::Load(const std::filesystem::path& path)
	{
		std::shared_ptr<Project> project = std::make_shared<Project>();

		ProjectSerializer serializer(project);
		if (serializer.Deserialize(path))
		{
			project->m_ProjectSolutionPath = std::filesystem::absolute(path);
			project->m_ProjectDirectory    = project->m_ProjectSolutionPath.parent_path();

			FileHelpers::CreateDirectoryIfNeeded(GetAssetDirectory  (project));
			FileHelpers::CreateDirectoryIfNeeded(GetScriptsDirectory(project));

			if (!project->EnsureScriptCSProj(project))
			{
				ATLAS_CORE_ERROR("Unable to load project {}", project->m_Config.Name);
				return nullptr;
			}

			s_ActiveProject = project;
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

	bool Project::EnsureScriptCSProj(std::shared_ptr<Project> project)
	{
		const std::filesystem::path scriptProjectPath = GetScriptCSProjPath(project);
		if (!std::filesystem::exists(scriptProjectPath))
		{
			std::ofstream projectFile(scriptProjectPath);
			if (!projectFile)
			{
				ATLAS_CORE_ERROR("Failed to create C# script project '{}'.", scriptProjectPath.string());
				return false;
			}

			projectFile <<
				"<Project Sdk=\"Microsoft.NET.Sdk\">\n"
				"  <PropertyGroup>\n"
				"    <TargetFramework>net48</TargetFramework>\n"
				"    <AssemblyName>$(MSBuildProjectName)</AssemblyName>\n"
				"    <RootNamespace>" << project->m_ProjectSolutionPath.stem().string() << "</RootNamespace>\n"
				"    <AppendTargetFrameworkToOutputPath>false</AppendTargetFrameworkToOutputPath>\n"
				"    <GenerateAssemblyInfo>false</GenerateAssemblyInfo>\n"
				"    <OutputPath>Binaries\\$(Configuration)\\</OutputPath>\n"
				"    <CopyLocalLockFileAssemblies>false</CopyLocalLockFileAssemblies>\n"
				"  </PropertyGroup>\n"
				"  <ItemGroup>\n"
				"    <Reference Include=\"Atlas-ScriptCore\">\n"
				"      <HintPath>$(AtlasScriptCoreDll)</HintPath>\n"
				"      <Private>false</Private>\n"
				"    </Reference>\n"
				"  </ItemGroup>\n"
				"</Project>\n";

			if (!projectFile)
			{
				ATLAS_CORE_ERROR("Failed writing C# script project '{}'.", scriptProjectPath.string());
				return false;
			}
		}

		const std::filesystem::path sourceDirectory = GetScriptsDirectory(project) / "Source";
		FileHelpers::CreateDirectoryIfNeeded(sourceDirectory);

		const std::filesystem::path starterScriptPath = sourceDirectory / "ExampleEntity.cs";
		if (!std::filesystem::exists(starterScriptPath))
		{
			std::ofstream starterScript(starterScriptPath);
			if (!starterScript)
			{
				ATLAS_CORE_ERROR("Failed to create starter C# script '{}'.", starterScriptPath.string());
				return false;
			}

			starterScript <<
				"using Atlas;\n"
				"\n"
				"namespace " << project->m_ProjectSolutionPath.stem().string() << "\n"
				"{\n"
				"    public class ExampleEntity : Entity\n"
				"    {\n"
				"        void OnCreate() { }\n"
				"        void OnUpdate(float ts) { }\n"
				"    }\n"
				"}\n";
			if (!starterScript)
			{
				ATLAS_CORE_ERROR("Failed writing starter C# script '{}'.", starterScriptPath.string());
				return false;
			}
		}

		return true;
	}
}