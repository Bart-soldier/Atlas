#pragma once

#include "Atlas/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanShader
	{
	public:
		VulkanShader(const vk::raii::Device& device, const std::filesystem::path& path);

		const vk::raii::ShaderModule& GetModule() const { return m_Module; }

	private:
		static std::vector<char> ReadFile(const std::filesystem::path& path);

		vk::raii::ShaderModule m_Module = nullptr;
	};
}
