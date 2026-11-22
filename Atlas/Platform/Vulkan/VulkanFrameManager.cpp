#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanFrameManager.h"

namespace Atlas
{
	VulkanFrameManager::VulkanFrameManager(
		const vk::raii::Device& device,
		uint32_t queueFamilyIndex,
		uint32_t framesInFlight,
		const std::vector<vk::Image>& swapChainImages)
		: m_FramesInFlight(framesInFlight), m_Device(device)
	{
		vk::CommandPoolCreateInfo poolInfo {
			.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
			.queueFamilyIndex = queueFamilyIndex
		};
		m_CommandPool = vk::raii::CommandPool(device, poolInfo);

		vk::CommandBufferAllocateInfo allocInfo {
			.commandPool        = m_CommandPool,
			.level              = vk::CommandBufferLevel::ePrimary,
			.commandBufferCount = m_FramesInFlight
		};
		m_CommandBuffers = vk::raii::CommandBuffers(device, allocInfo);

		m_ImageAvailableSemaphores.reserve(m_FramesInFlight);
		m_InFlightFences.reserve(m_FramesInFlight);
		for (uint32_t i = 0; i < m_FramesInFlight; ++i)
		{
			m_ImageAvailableSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
			m_InFlightFences.emplace_back(device, vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
		}

		m_RenderFinishedSemaphores.reserve(swapChainImages.size());
		for (size_t i = 0; i < swapChainImages.size(); ++i)
		{
			m_RenderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
		}
	}

	void VulkanFrameManager::RecreateRenderFinishedSemaphores(const std::vector<vk::Image>& swapChainImages)
	{
		m_RenderFinishedSemaphores.clear();
		m_RenderFinishedSemaphores.reserve(swapChainImages.size());
		for (size_t i = 0; i < swapChainImages.size(); ++i)
		{
			m_RenderFinishedSemaphores.emplace_back(m_Device, vk::SemaphoreCreateInfo());
		}
	}
}
