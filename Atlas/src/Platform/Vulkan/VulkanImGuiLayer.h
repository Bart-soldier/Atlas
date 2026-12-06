#pragma once

#include "Atlas/src/ImGui/ImGuiLayer.h"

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

		void SyncViewportTextures(uint32_t framesInFlight);
		void ClearViewportTextures();

	private:
		vk::raii::DescriptorPool m_DescriptorPool = nullptr;

		std::vector<VkDescriptorSet> m_ViewportTextures;
		std::vector<void*>           m_RegisteredImageViews;
	};
}
