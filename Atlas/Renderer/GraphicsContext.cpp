#include "Atlas/Renderer/GraphicsContext.h"
#include "Atlas/Renderer/RenderCommand.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"

namespace Atlas {

	std::unique_ptr<GraphicsContext> GraphicsContext::Create(void* window)
	{
		switch (RenderCommand::GetAPI())
		{
		case RendererAPI::API::None:
			return nullptr;
		case RendererAPI::API::Vulkan:
			return nullptr;
			return std::make_unique<VulkanContext>(static_cast<GLFWwindow*>(window));
		}

		return nullptr;
	}
}