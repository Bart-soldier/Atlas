#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanFrameManager.h"

namespace Atlas
{
	VulkanFrameManager::VulkanFrameManager(
		const vk::raii::Device&       device,
		const uint32_t&               queueIndex,
		const std::vector<vk::Image>& swapChainImages,
		      uint32_t                framesInFlight
	)
        : m_FramesInFlight(framesInFlight)
	{
		CreateCommandPool   (device, queueIndex);
        CreateCommandBuffers(device);
        CreateSyncObjects   (device, swapChainImages);
	}

	void VulkanFrameManager::CreateCommandPool(const vk::raii::Device& device, const uint32_t& queueIndex)
    {
        vk::CommandPoolCreateInfo poolInfo{
            .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = queueIndex
        };
        m_CommandPool = vk::raii::CommandPool(device, poolInfo);
    }

    void VulkanFrameManager::CreateCommandBuffers(const vk::raii::Device& device)
    {
        vk::CommandBufferAllocateInfo allocInfo{
            .commandPool        = m_CommandPool,
            .level              = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = m_FramesInFlight
        };

        m_CommandBuffers = vk::raii::CommandBuffers(device, allocInfo);
    }

    void VulkanFrameManager::CreateSyncObjects(
        const vk::raii::Device&       device,
        const std::vector<vk::Image>& swapChainImages)
    {
        assert(m_PresentCompleteSemaphores.empty() &&
               m_RenderFinishedSemaphores .empty() &&
               m_InFlightFences           .empty()   );

        m_RenderFinishedSemaphores.reserve(swapChainImages.size());

        for (size_t i = 0; i < swapChainImages.size(); ++i)
        {
            m_RenderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
        }

        m_PresentCompleteSemaphores.reserve(m_FramesInFlight);
        m_InFlightFences           .reserve(m_FramesInFlight);

        for (size_t i = 0; i < m_FramesInFlight; ++i)
        {
            m_PresentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
            m_InFlightFences           .emplace_back(device, vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
        }
    }
}
