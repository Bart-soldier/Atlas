#include "Editor/src/Platform/Vulkan/VulkanImGuiImage.h"

#include <backends/imgui_impl_vulkan.h>

namespace Atlas
{
	VulkanImGuiImage::VulkanImGuiImage(const std::filesystem::path& path)
	{
		m_Texture = Texture2D::Create(path, 1, false);

		Initialize();
	}

	VulkanImGuiImage::VulkanImGuiImage(const std::shared_ptr<Texture2D>& texture)
		: m_Texture(texture)
	{
		Initialize();
	}

	VulkanImGuiImage::~VulkanImGuiImage()
	{
		ImGui_ImplVulkan_RemoveTexture(reinterpret_cast<VkDescriptorSet>(m_Handle));
	}

	void VulkanImGuiImage::Initialize()
	{
		const auto& vkTexture = static_cast<const VulkanTexture2D&>(*m_Texture);

		m_Handle = ImGui_ImplVulkan_AddTexture(
			*vkTexture.GetSampler(),
			*vkTexture.GetImageView(),
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);
	}
}