#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanShader.h"

namespace Atlas
{
	VulkanShader::VulkanShader(const vk::raii::Device& device, const std::filesystem::path& path)
	{
		const std::vector<char> code = ReadFile(path);
		if (code.size() % sizeof(uint32_t) != 0)
		{
			throw std::runtime_error("SPIR-V file size is not aligned to 32 bits: " + path.string());
		}

		vk::ShaderModuleCreateInfo createInfo {
			.codeSize = code.size(),
			.pCode    = reinterpret_cast<const uint32_t*>(code.data())
		};
		m_Module = vk::raii::ShaderModule(device, createInfo);
	}

	std::vector<char> VulkanShader::ReadFile(const std::filesystem::path& path)
	{
		std::ifstream file(path, std::ios::ate | std::ios::binary);
		if (!file.is_open())
		{
			throw std::runtime_error("Failed to open shader: " + path.string());
		}

		const std::streamsize fileSize = file.tellg();
		std::vector<char> buffer(static_cast<size_t>(fileSize));
		file.seekg(0, std::ios::beg);
		file.read(buffer.data(), fileSize);
		return buffer;
	}
}
