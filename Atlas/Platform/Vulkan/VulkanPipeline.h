#pragma once

#include "Atlas/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanPipeline
	{
	public:
		VulkanPipeline(
			const vk::raii::Device&              device,
			const vk::SurfaceFormatKHR&          swapChainSurfaceFormat,
			const vk::raii::DescriptorSetLayout& descriptorSetLayout,
			const std::filesystem::path&         shaderPath
		);

		const vk::raii::Pipeline&       GetPipeline() const { return m_Pipeline; }
		const vk::raii::PipelineLayout& GetLayout()   const { return m_Layout; }

	private:
		vk::raii::PipelineLayout m_Layout   = nullptr;
		vk::raii::Pipeline       m_Pipeline = nullptr;
	};
}
