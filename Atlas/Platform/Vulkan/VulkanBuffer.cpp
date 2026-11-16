#include "Atlas/Platform/Vulkan/VulkanBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Renderer/Renderer.h"

namespace Atlas
{
	VulkanVertexBuffer::VulkanVertexBuffer(uint32_t size)
	{
		CreateBuffer(size);
	}

	VulkanVertexBuffer::VulkanVertexBuffer(const void* data, uint32_t size)
	{
		CreateBuffer(size);
		SetData(data, size);
	}

	VulkanVertexBuffer::~VulkanVertexBuffer()
	{
	}

	void VulkanVertexBuffer::CreateBuffer(uint32_t size)
	{
		vk::BufferCreateInfo bufferInfo {
			.size        = size,
			.usage       = vk::BufferUsageFlagBits::eVertexBuffer,
			.sharingMode = vk::SharingMode::eExclusive
		};

		const auto& device = (static_cast<const VulkanContext&>(Renderer::GetGraphicsContext())).GetDevice();

		m_Buffer = vk::raii::Buffer(device, bufferInfo);

		vk::MemoryRequirements memRequirements = m_Buffer.getMemoryRequirements();

		vk::MemoryAllocateInfo memoryAllocateInfo {
			.allocationSize  = memRequirements.size,
			.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent)
		};

		m_BufferMemory = vk::raii::DeviceMemory(device, memoryAllocateInfo);

		m_Buffer.bindMemory(*m_BufferMemory, 0);
	}

	uint32_t VulkanVertexBuffer::FindMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties)
	{
		const auto& physicalDevice = (static_cast<const VulkanContext&>(Renderer::GetGraphicsContext())).GetPhysicalDevice();

		vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; ++i)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		throw std::runtime_error("Failed to find suitable memory type!");
	}

	void VulkanVertexBuffer::Bind() const
	{
	}

	void VulkanVertexBuffer::SetData(const void* data, uint32_t size)
	{
		void* memory = m_BufferMemory.mapMemory(0, size);
		memcpy(memory, data, size);
		m_BufferMemory.unmapMemory();
	}

	const uint64_t VulkanVertexBuffer::GetRendererID() const
	{
		VkBuffer buffer = static_cast<VkBuffer>(*m_Buffer);
		return reinterpret_cast<uint64_t>(buffer);
	}
}