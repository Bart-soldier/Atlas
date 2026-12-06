#pragma once

#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/Buffer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanVertexBuffer : public VertexBuffer
	{
	public:
		VulkanVertexBuffer(uint32_t size);
		VulkanVertexBuffer(const void* data, uint32_t size);
		virtual ~VulkanVertexBuffer();

		virtual void Bind() const override;

		virtual void SetData(const void* data, uint32_t size) override;

		virtual const BufferLayout& GetLayout() const override { return m_Layout; }
		virtual void SetLayout(const BufferLayout& layout) override { m_Layout = layout; }

		const vk::raii::Buffer& GetBuffer() const { return m_VertexBuffer; }

	private:
		void Initialize(uint32_t size);

		BufferLayout m_Layout;

		vk::raii::Buffer       m_StagingBuffer       = nullptr;
		vk::raii::DeviceMemory m_StagingBufferMemory = nullptr;
		vk::raii::Buffer       m_VertexBuffer        = nullptr;
		vk::raii::DeviceMemory m_VertexBufferMemory  = nullptr;
	};

	class VulkanIndexBuffer : public IndexBuffer
	{
	public:
		VulkanIndexBuffer(uint32_t size);
		VulkanIndexBuffer(const void* data, uint32_t size);
		virtual ~VulkanIndexBuffer();

		virtual void Bind()   const override;
		virtual void Unbind() const override;

		virtual void SetData(const void* data, uint32_t size) override;

		virtual const uint32_t GetMaxCount()   const override { return m_MaxCount; }
		const vk::raii::Buffer& GetBuffer() const { return m_IndexBuffer; }

	private:
		void Initialize(uint32_t size);

		vk::raii::Buffer       m_StagingBuffer       = nullptr;
		vk::raii::DeviceMemory m_StagingBufferMemory = nullptr;
		vk::raii::Buffer       m_IndexBuffer         = nullptr;
		vk::raii::DeviceMemory m_IndexBufferMemory   = nullptr;

		uint32_t m_MaxCount;
	};
}