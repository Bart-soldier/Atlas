#pragma once

#include "Atlas/Renderer/GraphicsContext.h"
#include "Atlas/Core/Window.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanContext : public GraphicsContext
	{
	public:
		VulkanContext();

		virtual void Init() override;

	private:
		void CreateInstance();

		vk::raii::Context  m_Context;
		vk::raii::Instance m_Instance = nullptr;

#ifndef NDEBUG
		void SetupDebugMessenger();

		vk::raii::DebugUtilsMessengerEXT m_DebugMessenger   = nullptr;
		const std::vector<char const*>   m_ValidationLayers =
		{
			"VK_LAYER_KHRONOS_validation"
		};
#endif // !NDEBUG
	};
}