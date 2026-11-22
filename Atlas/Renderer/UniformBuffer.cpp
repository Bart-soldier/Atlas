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
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:  
			return std::make_shared<VulkanUniformBuffer>(size, binding);
		}

		assert(false);
		return nullptr;
	}
}