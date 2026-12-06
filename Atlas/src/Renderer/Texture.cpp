#include "Atlas/src/atlaspch.h"
#include "Atlas/src/Renderer/Texture.h"

#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanTexture.h"

namespace Atlas
{
	std::shared_ptr<Texture2D> Texture2D::Create(const TextureSpecification& specification, uint32_t binding, void* data)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanTexture2D>(specification, binding, data);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}

	std::shared_ptr<Texture2D> Texture2D::Create(const std::filesystem::path& path, uint32_t binding, const bool generateMips, const bool flipOnLoad)
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			ATLAS_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
			return nullptr;
		case Renderer::API::Vulkan:
			return std::make_shared<VulkanTexture2D>(path, binding, generateMips, flipOnLoad);
		}

		ATLAS_CORE_ASSERT(false, "Unknown RendererAPI!");
		return nullptr;
	}
}
