#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/GraphicsPipeline.h"
#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanGraphicsPipeline.h"

namespace Atlas
{
	std::shared_ptr<GraphicsPipeline> GraphicsPipeline::Create(const Shader& shader, const Descriptor& descriptor)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanGraphicsPipeline>(shader, descriptor);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}