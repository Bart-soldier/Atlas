#pragma once

#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"

#include "Atlas/Renderer/Descriptor.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanDescriptor : public Descriptor
	{
	public:
		VulkanDescriptor(
			const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
			const std::vector<std::shared_ptr<Texture>>& textures);

		const vk::raii::DescriptorSetLayout& GetLayout()         const { return m_Layout; }
		const vk::raii::DescriptorSet&       Get(uint32_t index) const { return m_Sets[index]; }

	private:
		vk::raii::DescriptorSetLayout m_Layout = nullptr;

		std::vector<vk::raii::DescriptorSet> m_Sets;
	};
}
