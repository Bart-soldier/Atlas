#include "Atlas/Renderer/GraphicsContext.h"
#include "Atlas/Renderer/RenderCommand.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"

namespace Atlas {

	std::unique_ptr<GraphicsContext> GraphicsContext::Create()
	{
		switch (RenderCommand::GetAPI())
		{
		case RendererAPI::API::None:
			return nullptr;
		case RendererAPI::API::Vulkan:
			return std::make_unique<VulkanContext>();
		}

		return nullptr;
	}
}