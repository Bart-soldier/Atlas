#pragma once

#include "Atlas/ImGui/ImGuiLayer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanImGuiLayer final : public ImGuiLayer
	{
	public:
		VulkanImGuiLayer();
		~VulkanImGuiLayer() override = default;

		void OnAttach() override;
		void OnDetach() override;

		void Begin() override;
		void End()   override;

		void RegisterViewportTexture(void* imageView);
		void RemoveViewportTexture();

	private:
		vk::raii::DescriptorPool m_DescriptorPool      = nullptr;
		VkDescriptorSet          m_ViewportTexture     = VK_NULL_HANDLE;
		void*                    m_RegisteredImageView = nullptr;
	};
}
