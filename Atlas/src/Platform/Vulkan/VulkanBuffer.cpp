#include "Atlas/src/Platform/Vulkan/VulkanBuffer.h"

#include "Atlas/src/Platform/Vulkan/VulkanUtils.h"

namespace Atlas
{
	VulkanVertexBuffer::VulkanVertexBuffer(uint32_t size)
	{
		Initialize(size);
	}

	VulkanVertexBuffer::VulkanVertexBuffer(const void* data, uint32_t size)
	{
		Initialize(size);
		SetData(data, size);
	}

	VulkanVertexBuffer::~VulkanVertexBuffer()
	{
	}

	void VulkanVertexBuffer::Initialize(uint32_t size)
	{
		auto [stagingBuffer, stagingBufferMemory] = VulkanUtils::CreateBuffer(
			size,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);
		m_StagingBuffer       = std::move(stagingBuffer);
		m_StagingBufferMemory = std::move(stagingBufferMemory);

		auto [vertexBuffer, vertexBufferMemory] = VulkanUtils::CreateBuffer(
			size,
			vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		);
		m_VertexBuffer       = std::move(vertexBuffer);
		m_VertexBufferMemory = std::move(vertexBufferMemory);
	}

	void VulkanVertexBuffer::Bind() const
	{
	}

	void VulkanVertexBuffer::SetData(const void* data, uint32_t size)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device&      device              = context.GetDevice();
		const vk::raii::CommandPool& transferCommandPool = context.GetTransferCommandPool();
		const vk::raii::Queue&       queue               = context.GetQueue();

		void* memory = m_StagingBufferMemory.mapMemory(0, size);
		memcpy(memory, data, size);
		m_StagingBufferMemory.unmapMemory();

		vk::raii::CommandBuffer commandBuffer = VulkanUtils::BeginSingleTimeCommands(device, transferCommandPool);
		commandBuffer.copyBuffer(m_StagingBuffer, m_VertexBuffer, vk::BufferCopy(0, 0, size));
		VulkanUtils::EndSingleTimeCommands(device, queue, commandBuffer);
	}

	VulkanIndexBuffer::VulkanIndexBuffer(uint32_t size)
		: m_MaxCount(size / sizeof(uint32_t))
	{
		Initialize(size);
	}

	VulkanIndexBuffer::VulkanIndexBuffer(const void* data, uint32_t size)
		: m_MaxCount(size / sizeof(uint32_t))
	{
		Initialize(size);
		SetData(data, size);
	}

	VulkanIndexBuffer::~VulkanIndexBuffer()
	{
	}

	void VulkanIndexBuffer::Initialize(uint32_t size)
	{
		auto [stagingBuffer, stagingBufferMemory] = VulkanUtils::CreateBuffer(
			size,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);
		m_StagingBuffer       = std::move(stagingBuffer);
		m_StagingBufferMemory = std::move(stagingBufferMemory);

		auto [indexBuffer, indexBufferMemory] = VulkanUtils::CreateBuffer(
			size,
			vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		);
		m_IndexBuffer       = std::move(indexBuffer);
		m_IndexBufferMemory = std::move(indexBufferMemory);
	}

	void VulkanIndexBuffer::Bind() const
	{
	}

	void VulkanIndexBuffer::Unbind() const
	{
	}

	void VulkanIndexBuffer::SetData(const void* data, uint32_t size)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device&      device              = context.GetDevice();
		const vk::raii::CommandPool& transferCommandPool = context.GetTransferCommandPool();
		const vk::raii::Queue&       queue               = context.GetQueue();

		void* memory = m_StagingBufferMemory.mapMemory(0, size);
		memcpy(memory, data, size);
		m_StagingBufferMemory.unmapMemory();

		vk::raii::CommandBuffer commandBuffer = VulkanUtils::BeginSingleTimeCommands(device, transferCommandPool);
		commandBuffer.copyBuffer(m_StagingBuffer, m_IndexBuffer, vk::BufferCopy(0, 0, size));
		VulkanUtils::EndSingleTimeCommands(device, queue, commandBuffer);
	}

}