#pragma once

#include "Atlas/src/Renderer/Buffer.h"

#include <glm/glm.hpp>

namespace Atlas
{	
	enum class ShaderStage
	{
		None     = 0,
		Vertex   = 1,
		Fragment = 2
	};

	struct ShaderStageProp
	{
		ShaderStage           Stage;
		std::string           EntryPoint;
		std::filesystem::path Path;
	};

	class Shader
	{
	public:
		virtual ~Shader() = default;

		//virtual void Bind() const = 0;
		//virtual void Unbind() const = 0;

		//virtual void SetInt(const std::string& name, int value) = 0;
		//virtual void SetIntArray(const std::string& name, int* values, uint32_t count) = 0;
		//virtual void SetFloat(const std::string& name, float value) = 0;
		//virtual void SetFloat2(const std::string& name, const glm::vec2& value) = 0;
		//virtual void SetFloat3(const std::string& name, const glm::vec3& value) = 0;
		//virtual void SetFloat4(const std::string& name, const glm::vec4& value) = 0;
		//virtual void SetMat4(const std::string& name, const glm::mat4& value) = 0;
	
		virtual void SetLayout(const BufferLayout& layout, uint32_t binding) = 0;

		virtual const std::string& GetName() const = 0;

		static std::shared_ptr<Shader> Create(const std::initializer_list<ShaderStageProp>& stageProps, std::string name = {});
	};

	class ShaderLibrary
	{
	public:
		void Add(const std::string& name, const std::shared_ptr<Shader>& shader);
		void Add(const std::shared_ptr<Shader>& shader);
		std::shared_ptr<Shader> Load(const std::initializer_list<ShaderStageProp>& stageProps, std::string name = {});
	
		std::shared_ptr<Shader> Get(const std::string& name);

		bool Exists(const std::string& name) const;

	private:
		std::unordered_map<std::string, std::shared_ptr<Shader>> m_Shaders;
	};
}
