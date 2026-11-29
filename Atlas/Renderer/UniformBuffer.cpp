#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/UniformBuffer.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	std::shared_ptr<UniformBuffer> UniformBuffer::Create(uint32_t size, uint32_t binding)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:  
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:  
			return std::make_shared<VulkanUniformBuffer>(size, binding);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}