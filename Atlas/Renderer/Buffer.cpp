#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanBuffer.h"

namespace Atlas
{
	std::shared_ptr<VertexBuffer> VertexBuffer::Create(uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false, "Renderer::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanVertexBuffer>(size);
		}

		assert(false, "Unknown RendererAPI!");
		return nullptr;
	}

	std::shared_ptr<VertexBuffer> VertexBuffer::Create(const void* data, uint32_t size)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false, "Renderer::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanVertexBuffer>(data, size);
		}

		assert(false, "Unknown RendererAPI!");
		return nullptr;
	}
}