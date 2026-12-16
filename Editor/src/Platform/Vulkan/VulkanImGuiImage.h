#pragma once

#include "Editor/src/Utils/ImGuiImage.h"

#include "Atlas/src/Platform/Vulkan/VulkanTexture.h"

namespace Atlas
{
	class VulkanImGuiImage : public ImGuiImage
	{
	public:
		VulkanImGuiImage(const std::filesystem::path& path, bool sprite = false);
		VulkanImGuiImage(const std::shared_ptr<Texture2D>& texture);
		virtual ~VulkanImGuiImage();

		virtual bool IsLoaded() const override { return m_Texture == nullptr ? false : m_Texture->IsLoaded(); }

		virtual       std::shared_ptr<Texture2D> GetTexture()    const override { return m_Texture; }
		virtual const uint64_t&                  GetHandle()     const override { return reinterpret_cast<const uint64_t&>(m_Handle); }

		virtual uint32_t GetRendererID() const override { return m_Texture->GetRendererID(); }
		virtual uint32_t GetWidth()      const override { return m_Texture->GetWidth(); }
		virtual uint32_t GetHeight()     const override { return m_Texture->GetHeight(); }

	private:
		void Initialize();

		std::shared_ptr<Texture2D> m_Texture;
		VkDescriptorSet m_Handle;
	};
}