#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/GraphicsPipeline.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanGraphicsPipeline.h"

namespace Atlas
{
	std::shared_ptr<GraphicsPipeline> GraphicsPipeline::Create(const Shader& shader)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanGraphicsPipeline>(shader);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}