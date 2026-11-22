#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/ImGuiLayer.h"
#include "Atlas/Renderer/Renderer.h"
#include "Atlas/Platform/Vulkan/VulkanImGuiLayer.h"

namespace Atlas
{
	void ImGuiLayer::OnEvent(Event& event)
	{
	}

	std::unique_ptr<ImGuiLayer> ImGuiLayer::Create()
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::Vulkan:
			return std::make_unique<VulkanImGuiLayer>();
		case Renderer::API::None:
		default:
			assert(false);
			return nullptr;
		}
	}
}
