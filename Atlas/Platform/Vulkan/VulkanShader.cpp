#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanShader.h"
#include "Atlas/Platform/Vulkan/VulkanContext.h"

#include "Atlas/Renderer/Renderer.h"

namespace Atlas
{
	namespace Utils
	{
		static vk::ShaderStageFlagBits ShaderStageToShaderStageFlagBits(ShaderStage stage)
		{
			switch (stage)
			{
			case ShaderStage::Vertex:
				return vk::ShaderStageFlagBits::eVertex;
			case ShaderStage::Fragment:
				return vk::ShaderStageFlagBits::eFragment;
			}
			ATLAS_CORE_ASSERT(false);
			return (vk::ShaderStageFlagBits)0;
		}

		static const char* GetCacheDirectory()
		{
			// TODO: make sure the assets directory is valid
			return "assets/cache/shader/vulkan";
		}

		static void CreateCacheDirectoryIfNeeded()
		{
			std::string cacheDirectory = GetCacheDirectory();
			if (!std::filesystem::exists(cacheDirectory))
			{
				std::filesystem::create_directories(cacheDirectory);
			}
		}
	}

	VulkanShader::VulkanShader(std::span<const ShaderProp> stages, std::string name)
	{
		m_Name = name.empty() ? stages.front().Path.stem().string() : std::move(name);

		const VulkanContext&    context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device  = context.GetDevice();

		//Utils::CreateCacheDirectoryIfNeeded();

		m_EntryNames.reserve(stages.size());
		m_Stages    .reserve(stages.size());
		m_Paths     .reserve(stages.size());
		m_Modules   .reserve(stages.size());

		std::vector<size_t> moduleIndices;
		moduleIndices.reserve(stages.size());

		for (const ShaderProp& stage : stages)
		{
			const std::filesystem::path& path = stage.Path;

			auto it = std::find(m_Paths.begin(), m_Paths.end(), path);
			size_t moduleIndex = static_cast<size_t>(std::distance(m_Paths.begin(), it));

			if (it == m_Paths.end())
			{
				m_Paths  .push_back(path);
				m_Modules.push_back(CreateModule(device, ReadFile(path)));
			}

			moduleIndices.push_back(moduleIndex);
			m_EntryNames .push_back(stage.EntryPoint);
		}

		for (size_t i = 0; i < stages.size(); ++i)
		{
			m_Stages.push_back(
				CreateStageInfo(
					Utils::ShaderStageToShaderStageFlagBits(stages[i].Stage),
					m_Modules[moduleIndices[i]],
					m_EntryNames[i]
				)
			);
		}
	}

	VulkanShader::~VulkanShader()
	{
	}

	vk::raii::ShaderModule VulkanShader::CreateModule(const vk::raii::Device& device, const std::string& source)
	{
		vk::ShaderModuleCreateInfo createInfo {
			.codeSize = source.size(),
			.pCode    = reinterpret_cast<const uint32_t*>(source.data())
		};

		return vk::raii::ShaderModule(device, createInfo);
	}

	vk::PipelineShaderStageCreateInfo VulkanShader::CreateStageInfo(vk::ShaderStageFlagBits stageFlag, const vk::raii::ShaderModule& module, const std::string& entryPoint)
	{
		vk::PipelineShaderStageCreateInfo shaderStageInfo {
			.stage  = stageFlag,
			.module = module,
			.pName  = entryPoint.c_str()
		};

		return shaderStageInfo;
	}

	std::string VulkanShader::ReadFile(const std::filesystem::path& path)
	{
		std::string result;
		std::ifstream in(path, std::ios::in | std::ios::binary); // ifstream closes itself due to RAII
		if (in)
		{
			in.seekg(0, std::ios::end);
			size_t size = in.tellg();
			if (size != -1)
			{
				result.resize(size);
				in.seekg(0, std::ios::beg);
				in.read(&result[0], size);
			}
			else
			{
				ATLAS_CORE_ERROR("Could not read from file '{0}'", path.string());
			}
		}
		else
		{
			ATLAS_CORE_ERROR("Could not open file '{0}'", path.string());
		}

		return result;
	}
}
