#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanUniformBuffer.h"

#include "Atlas/src/Platform/Vulkan/VulkanUtils.h"
#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"

namespace Atlas
{
	VulkanUniformBuffer::VulkanUniformBuffer(uint32_t size, uint32_t binding)
		: m_Size(size)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const VulkanContext&     context     = static_cast<const VulkanContext&>    (Renderer::GetGraphicsContext());
		const vk::raii::Device&         device         = context.GetDevice();
		const vk::raii::PhysicalDevice& physicalDevice = context.GetPhysicalDevice();

		for (size_t i = 0; i < rendererAPI.GetFramesInFlight(); ++i)
		{
			auto [buffer, bufferMemory] = VulkanUtils::CreateBuffer(
				device,
				physicalDevice,
				size,
				vk::BufferUsageFlagBits::eUniformBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			);

			m_UniformBuffers      .emplace_back(std::move(buffer));
			m_UniformBuffersMemory.emplace_back(std::move(bufferMemory));
			m_UniformBuffersMapped.emplace_back(m_UniformBuffersMemory.back().mapMemory(0, size));
		}

		m_LayoutBinding = {
            .binding         = binding,
            .descriptorType  = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = 1,
            .stageFlags      = vk::ShaderStageFlagBits::eVertex
        };
	}

	VulkanUniformBuffer::~VulkanUniformBuffer()
	{
	}

	void VulkanUniformBuffer::SetData(const void* data, uint32_t size, uint32_t offset)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		if (data == nullptr || offset > m_Size || size > m_Size - offset)
		{
			ATLAS_CORE_ERROR("Uniform buffer write exceeds the allocated buffer.");
		}

		std::byte* destination = static_cast<std::byte*>(m_UniformBuffersMapped[rendererAPI.GetFrameIndex()]);
		memcpy(destination + offset, data, size);
	}
}