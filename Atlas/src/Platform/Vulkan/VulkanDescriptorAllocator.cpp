#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanDescriptorAllocator.h"

namespace Atlas
{
	VulkanDescriptorAllocator::VulkanDescriptorAllocator(
		const vk::raii::Device&          device,
		      VulkanDescriptorPoolConfig config
	)
		: m_Device(device), m_Config(std::move(config))
	{
		if (m_Config.maxSets == 0 || m_Config.poolSizes.empty())
		{
			throw std::invalid_argument("Descriptor pool configuration must not be empty");
		}
		m_Pools.emplace_back(CreatePool());
	}

	vk::raii::DescriptorPool VulkanDescriptorAllocator::CreatePool() const
	{
		vk::DescriptorPoolCreateInfo poolInfo {
			.flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet | vk::DescriptorPoolCreateFlagBits::eUpdateAfterBind,
			.maxSets       = m_Config.maxSets,
			.poolSizeCount = static_cast<uint32_t>(m_Config.poolSizes.size()),
			.pPoolSizes    = m_Config.poolSizes.data()
		};

		return vk::raii::DescriptorPool(m_Device, poolInfo);
	}

	std::vector<vk::raii::DescriptorSet> VulkanDescriptorAllocator::Allocate(
		const std::vector<vk::DescriptorSetLayout>& layouts)
	{
		if (layouts.empty())
		{
			throw std::invalid_argument("At least one descriptor set layout is required");
		}

		vk::DescriptorSetAllocateInfo allocInfo {
			.descriptorPool     = *m_Pools.back(),
			.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
			.pSetLayouts        = layouts.data()
		};

		try
		{
			return m_Device.allocateDescriptorSets(allocInfo);
		}
		catch (const vk::OutOfPoolMemoryError&)
		{
		}
		catch (const vk::FragmentedPoolError&)
		{
		}

		m_Pools.emplace_back(CreatePool());
		allocInfo.descriptorPool = *m_Pools.back();
		return m_Device.allocateDescriptorSets(allocInfo);
	}
}
