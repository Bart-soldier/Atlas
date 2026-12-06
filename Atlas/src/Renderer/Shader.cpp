#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/Shader.h"
#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanShader.h"

namespace Atlas
{
	std::shared_ptr<Shader> Shader::Create(const std::initializer_list<ShaderStageProp>& stageProps, std::string name)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanShader>(stageProps, name);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}

	void ShaderLibrary::Add(const std::string& name, const std::shared_ptr<Shader>& shader)
	{
		ATLAS_CORE_ASSERT(!Exists(name), "Shader already exists!");
		m_Shaders[name] = shader;
	}

	void ShaderLibrary::Add(const std::shared_ptr<Shader>& shader)
	{
		auto& name = shader->GetName();
		Add(name, shader);
	}

	std::shared_ptr<Shader> ShaderLibrary::Load(const std::initializer_list<ShaderStageProp>& stageProps, std::string name)
	{
		auto shader = Shader::Create(stageProps, name);
		Add(shader);
		return shader;
	}

	std::shared_ptr<Shader> ShaderLibrary::Get(const std::string& name)
	{
		ATLAS_CORE_ASSERT(Exists(name), "Shader not found!");
		return m_Shaders[name];
	}

	bool ShaderLibrary::Exists(const std::string& name) const
	{
		return m_Shaders.find(name) != m_Shaders.end();
	}
}