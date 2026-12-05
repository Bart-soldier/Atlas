#include "Editor/Utils/ImGuiImage.h"

#include "Editor/Platform/Vulkan/VulkanImGuiImage.h"

#include <Atlas/Renderer/Renderer.h>

namespace Atlas
{
	std::shared_ptr<ImGuiImage> ImGuiImage::Create(const std::filesystem::path& path)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanImGuiImage>(path);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}

	std::shared_ptr<ImGuiImage> ImGuiImage::Create(const std::shared_ptr<Texture2D>& texture)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanImGuiImage>(texture);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}