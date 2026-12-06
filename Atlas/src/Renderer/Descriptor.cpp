#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/Descriptor.h"
#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanDescriptor.h"

namespace Atlas
{
	std::shared_ptr<Descriptor> Descriptor::Create(
		const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
		const std::vector<std::shared_ptr<Texture2D>>& textures)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:  
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:  
			return std::make_shared<VulkanDescriptor>(uniformBuffers, textures);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}