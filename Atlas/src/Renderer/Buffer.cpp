#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/Buffer.h"
#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanBuffer.h"

namespace Atlas
{
	std::shared_ptr<VertexBuffer> VertexBuffer::Create(uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanVertexBuffer>(size);
		}

		assert(false);
		return nullptr;
	}

	std::shared_ptr<VertexBuffer> VertexBuffer::Create(const void* data, uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanVertexBuffer>(data, size);
		}

		assert(false);
		return nullptr;
	}

	std::shared_ptr<IndexBuffer> IndexBuffer::Create(uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanIndexBuffer>(size);
		}

		assert(false);
		return nullptr;
	}

	std::shared_ptr<IndexBuffer> IndexBuffer::Create(const void* data, uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanIndexBuffer>(data, size);
		}

		assert(false);
		return nullptr;
	}
}