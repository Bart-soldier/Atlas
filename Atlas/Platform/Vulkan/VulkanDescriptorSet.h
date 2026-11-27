#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanDescriptorSetLayout
	{
	public:
		VulkanDescriptorSetLayout(
			const vk::raii::Device&                            device,
			const std::vector<vk::DescriptorSetLayoutBinding>& bindings
		);

		const vk::raii::DescriptorSetLayout& GetLayout() const { return m_Layout; }

	private:
		vk::raii::DescriptorSetLayout m_Layout = nullptr;
	};

	class VulkanDescriptorSet
	{
	public:
		VulkanDescriptorSet(
			const vk::raii::Device&              device,
			      VulkanDescriptorAllocator&     allocator,
			const vk::raii::DescriptorSetLayout& layout,
			      uint32_t                       count);

		const vk::raii::DescriptorSet& Get(uint32_t index) const { return m_Sets[index]; }

		void WriteUniformBuffer(
			const vk::raii::Device& device,
			      uint32_t          index,
			      uint32_t          binding,
			const vk::raii::Buffer& buffer,
			      vk::DeviceSize    range);

	private:
		std::vector<vk::raii::DescriptorSet> m_Sets;
	};
}
