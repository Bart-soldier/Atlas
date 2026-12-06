#pragma once

#include "Atlas/src/Renderer/GraphicsPipeline.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanGraphicsPipeline : public GraphicsPipeline
	{
	public:
		VulkanGraphicsPipeline(const Shader& shader, const Descriptor& descriptor);
		virtual ~VulkanGraphicsPipeline();

		const vk::raii::Pipeline&       GetPipeline() const { return m_Pipeline; }
		const vk::raii::PipelineLayout& GetLayout()   const { return m_Layout; }

	private:
		vk::raii::PipelineLayout m_Layout   = nullptr;
		vk::raii::Pipeline       m_Pipeline = nullptr;
	};
}
