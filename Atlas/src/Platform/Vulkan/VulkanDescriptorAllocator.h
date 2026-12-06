#pragma once

#include "Atlas/src/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	struct VulkanDescriptorPoolConfig
	{
		uint32_t maxSets = 64;
		std::vector<vk::DescriptorPoolSize> poolSizes = {
			{ vk::DescriptorType::eUniformBuffer,        maxSets },
			{ vk::DescriptorType::eCombinedImageSampler, maxSets },
			{ vk::DescriptorType::eStorageBuffer,        maxSets },
			{ vk::DescriptorType::eStorageImage,         maxSets },
			{ vk::DescriptorType::eSampler,              maxSets }
		};
	};

	class VulkanDescriptorAllocator
	{
	public:
		explicit VulkanDescriptorAllocator(
			const vk::raii::Device&          device,
			      VulkanDescriptorPoolConfig config = {}
		);

		std::vector<vk::raii::DescriptorSet> Allocate(
			const std::vector<vk::DescriptorSetLayout>& layouts
		);

	private:
		vk::raii::DescriptorPool CreatePool() const;

		const vk::raii::Device& m_Device;

		VulkanDescriptorPoolConfig            m_Config;
		std::vector<vk::raii::DescriptorPool> m_Pools;
	};
}
