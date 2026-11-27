#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanUtils.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

namespace Atlas
{
	VulkanUniformBuffer::VulkanUniformBuffer(uint32_t size, uint32_t binding)
		: m_Size(size), m_Binding(binding)
	{
		if (size == 0)
		{
			throw std::invalid_argument("Uniform buffer size must be greater than zero");
		}
		if (binding != 0)
		{
			throw std::invalid_argument("The current Vulkan descriptor layout only supports binding 0");
		}

		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		for (size_t i = 0; i < rendererAPI.GetFramesInFlight(); ++i)
		{
			auto [buffer, bufferMemory] = Utils::CreateBuffer(
				size,
				vk::BufferUsageFlagBits::eUniformBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			);

			m_UniformBuffers      .emplace_back(std::move(buffer));
			m_UniformBuffersMemory.emplace_back(std::move(bufferMemory));
			m_UniformBuffersMapped.emplace_back(m_UniformBuffersMemory.back().mapMemory(0, size));
		}

		CreateDescriptorSets(size);
	}

	VulkanUniformBuffer::~VulkanUniformBuffer()
	{
	}

	void VulkanUniformBuffer::SetData(const void* data, uint32_t size, uint32_t offset)
	{
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		if (data == nullptr || offset > m_Size || size > m_Size - offset)
		{
			throw std::out_of_range("Uniform buffer write exceeds the allocated buffer");
		}

		std::byte* destination = static_cast<std::byte*>(m_UniformBuffersMapped[rendererAPI.GetFrameIndex()]);
		memcpy(destination + offset, data, size);
	}

	void VulkanUniformBuffer::CreateDescriptorSets(uint32_t size)
	{
		VulkanRendererAPI& rendererAPI = static_cast<VulkanRendererAPI&>  (Renderer::GetRendererAPI());
		const VulkanContext& context   = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());

		const vk::raii::DescriptorSetLayout& descriptorSetLayout = rendererAPI.GetDescriptorSetLayout();
		const vk::raii::Device&              device              = context.GetDevice();

		m_DescriptorSets = std::make_unique<VulkanDescriptorSet>(
			device,
			rendererAPI.GetDescriptorAllocator(),
			descriptorSetLayout,
			rendererAPI.GetFramesInFlight()
		);

        for (size_t i = 0; i < rendererAPI.GetFramesInFlight(); i++)
        {
			m_DescriptorSets->WriteUniformBuffer(device, static_cast<uint32_t>(i), m_Binding, m_UniformBuffers[i], size);
        }
	}
}