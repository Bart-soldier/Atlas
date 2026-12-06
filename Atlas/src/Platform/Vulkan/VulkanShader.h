#pragma once

#include "Atlas/src/Renderer/Shader.h"

#include "Atlas/src/Renderer/Buffer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanShader : public Shader
	{
	public:
		VulkanShader(const std::initializer_list<ShaderStageProp>& stageProps, std::string name = {});
		virtual ~VulkanShader();

		//void Bind() const override;
		//void Unbind() const override;

		//virtual void SetInt(const std::string& name, int value) override;
		//virtual void SetIntArray(const std::string& name, int* values, uint32_t count) override;
		//virtual void SetFloat(const std::string& name, float value) override;
		//virtual void SetFloat2(const std::string& name, const glm::vec2& value) override;
		//virtual void SetFloat3(const std::string& name, const glm::vec3& value) override;
		//virtual void SetFloat4(const std::string& name, const glm::vec4& value) override;
		//virtual void SetMat4(const std::string& name, const glm::mat4& value) override;

		virtual void SetLayout(const BufferLayout& layout, uint32_t binding) override { m_Layouts[binding] = layout; }

		virtual const std::string& GetName() const override { return m_Name; }

		const std::vector<vk::PipelineShaderStageCreateInfo>&  GetShaderStages()          const { return m_Stages; }
		      std::vector<vk::VertexInputBindingDescription>   GetBindingDescriptions()   const;
			  std::vector<vk::VertexInputAttributeDescription> GetAttributeDescriptions() const;

	private:
		vk::raii::ShaderModule            CreateModule(const vk::raii::Device& device, const std::string& source);
		vk::PipelineShaderStageCreateInfo CreateStageInfo(vk::ShaderStageFlagBits stageFlag, const vk::raii::ShaderModule& module, const std::string& entryPoint);
		
		std::string ReadFile(const std::filesystem::path& path);

		std::vector<std::filesystem::path>             m_Paths;
		std::vector<std::string>                       m_EntryNames;
		std::vector<vk::PipelineShaderStageCreateInfo> m_Stages;
		std::vector<vk::raii::ShaderModule>            m_Modules;

		std::string m_Name;
		std::unordered_map<uint32_t, BufferLayout> m_Layouts;
	};
}
