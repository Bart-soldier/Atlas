#pragma once

#include "Atlas/Renderer/ImGuiLayer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanImGuiLayer final : public ImGuiLayer
	{
	public:
		VulkanImGuiLayer();
		~VulkanImGuiLayer() override;

		void Begin() override;
		void End() override;

	private:
		vk::raii::DescriptorPool m_DescriptorPool = nullptr;
	};
}
