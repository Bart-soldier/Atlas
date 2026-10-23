#include "Atlas/Renderer/RendererAPI.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

namespace Atlas
{
	RendererAPI::API RendererAPI::s_API = RendererAPI::API::Vulkan;

	std::unique_ptr<RendererAPI> RendererAPI::Create()
	{
		switch (s_API)
		{
		case RendererAPI::API::None:
			return nullptr;
		case RendererAPI::API::Vulkan:
			return std::make_unique<VulkanRendererAPI>();
		}

		return nullptr;
	}
}