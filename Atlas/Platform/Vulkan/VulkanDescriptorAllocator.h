#pragma once

#include "Atlas/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	struct VulkanDescriptorPoolConfig
	{
		uint32_t maxSets = 64;
		std::vector<vk::DescriptorPoolSize> poolSizes = {
			{ vk::DescriptorType::eUniformBuffer,        64 },
			{ vk::DescriptorType::eCombinedImageSampler, 64 },
			{ vk::DescriptorType::eStorageBuffer,        64 },
			{ vk::DescriptorType::eStorageImage,         64 },
			{ vk::DescriptorType::eSampler,              64 }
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
