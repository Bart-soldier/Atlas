#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanUtils.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

namespace Atlas
{
	VulkanUniformBuffer::VulkanUniformBuffer(uint32_t size, uint32_t binding)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		for (size_t i = 0; i < rendererAPI.GetMaxFramesInFlight(); ++i)
		{
			auto [buffer, bufferMemory] = Utils::CreateBuffer(
				size,
				vk::BufferUsageFlagBits::eUniformBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			);

			m_UniformBuffers.emplace_back(std::move(buffer));
			m_UniformBuffersMemory.emplace_back(std::move(bufferMemory));
			m_UniformBuffersMapped.emplace_back(m_UniformBuffersMemory.back().mapMemory(0, size));
		}

		CreateDescriptorSets(size, binding);
	}

	VulkanUniformBuffer::~VulkanUniformBuffer()
	{
	}

	void VulkanUniformBuffer::SetData(const void* data, uint32_t size, uint32_t offset)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		memcpy(m_UniformBuffersMapped[rendererAPI.GetFrameIndex()], data, size);

	}

	void VulkanUniformBuffer::CreateDescriptorSets(uint32_t size, uint32_t binding)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const vk::raii::DescriptorPool&      descriptorPool      = rendererAPI.GetDescriptorPool();
		const vk::raii::DescriptorSetLayout& descriptorSetLayout = rendererAPI.GetDescriptorSetLayout();

		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		std::vector<vk::DescriptorSetLayout> layouts(rendererAPI.GetMaxFramesInFlight(), *descriptorSetLayout);

        vk::DescriptorSetAllocateInfo allocInfo {
            .descriptorPool     = descriptorPool,
            .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
            .pSetLayouts        = layouts.data()
        };

        m_DescriptorSets = device.allocateDescriptorSets(allocInfo);

        for (size_t i = 0; i < rendererAPI.GetMaxFramesInFlight(); i++)
        {
            vk::DescriptorBufferInfo bufferInfo {
                .buffer = m_UniformBuffers[i],
                .offset = 0,
                .range  = size
            };

            vk::WriteDescriptorSet descriptorWrite {
                .dstSet          = m_DescriptorSets[i],
                .dstBinding      = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType  = vk::DescriptorType::eUniformBuffer,
                .pBufferInfo     = &bufferInfo
            };

            device.updateDescriptorSets(descriptorWrite, {});
        }
	}
}