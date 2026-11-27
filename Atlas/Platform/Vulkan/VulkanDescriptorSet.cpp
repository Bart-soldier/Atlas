#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanDescriptorSet.h"

namespace Atlas
{
	VulkanDescriptorSetLayout::VulkanDescriptorSetLayout(
		const vk::raii::Device&                            device,
		const std::vector<vk::DescriptorSetLayoutBinding>& bindings
	)
	{
		vk::DescriptorSetLayoutCreateInfo layoutInfo {
			.bindingCount = static_cast<uint32_t>(bindings.size()),
			.pBindings    = bindings.data()
		};
		m_Layout = vk::raii::DescriptorSetLayout(device, layoutInfo);
	}

	VulkanDescriptorSet::VulkanDescriptorSet(
		const vk::raii::Device&              device,
		      VulkanDescriptorAllocator&     allocator,
		const vk::raii::DescriptorSetLayout& layout,
		      uint32_t                       count)
	{
		if (count == 0)
		{
			throw std::invalid_argument("Descriptor set count must be greater than zero");
		}

		std::vector<vk::DescriptorSetLayout> layouts(count, *layout);
		m_Sets = allocator.Allocate(layouts);
	}

	void VulkanDescriptorSet::WriteUniformBuffer(
		const vk::raii::Device& device,
		      uint32_t          index,
		      uint32_t          binding,
		const vk::raii::Buffer& buffer,
		      vk::DeviceSize    range
	)
	{
		vk::DescriptorBufferInfo bufferInfo {
			.buffer = buffer,
			.offset = 0,
			.range  = range
		};
		vk::WriteDescriptorSet descriptorWrite {
			.dstSet          = m_Sets.at(index),
			.dstBinding      = binding,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType  = vk::DescriptorType::eUniformBuffer,
			.pBufferInfo     = &bufferInfo
		};
		device.updateDescriptorSets(descriptorWrite, {});
	}
}
