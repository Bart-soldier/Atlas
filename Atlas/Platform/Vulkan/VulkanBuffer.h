#pragma once

#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/Buffer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	struct Vertex
	{
		glm::vec2 Position;
		glm::vec3 Color;

		static vk::VertexInputBindingDescription GetBindingDescription()
		{
			return
			{
				.binding   = 0,
				.stride    = sizeof(Vertex),
				.inputRate = vk::VertexInputRate::eVertex
			};
		}

		static std::array<vk::VertexInputAttributeDescription, 2> GetAttributeDescriptions()
		{
			return
			{
				{
					{
						.location = 0,
						.binding  = 0,
						.format   = vk::Format::eR32G32Sfloat,
						.offset   = offsetof(Vertex, Position)
					 },
					 {
						 .location = 1,
						 .binding  = 0,
						 .format   = vk::Format::eR32G32B32Sfloat,
						 .offset   = offsetof(Vertex, Color)
					 }
				}
			};
		}
	};

	class VulkanVertexBuffer : public VertexBuffer
	{
	public:
		VulkanVertexBuffer(uint32_t size);
		VulkanVertexBuffer(const void* data, uint32_t size);
		virtual ~VulkanVertexBuffer();

		virtual void Bind() const override;

		virtual void SetData(const void* data, uint32_t size) override;

		const vk::raii::Buffer& GetBuffer() const { return m_VertexBuffer; }

	private:
		void Init(uint32_t size);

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
		void Init(uint32_t size);

		vk::raii::Buffer       m_StagingBuffer       = nullptr;
		vk::raii::DeviceMemory m_StagingBufferMemory = nullptr;
		vk::raii::Buffer       m_IndexBuffer         = nullptr;
		vk::raii::DeviceMemory m_IndexBufferMemory   = nullptr;

		uint32_t m_MaxCount;
	};
}