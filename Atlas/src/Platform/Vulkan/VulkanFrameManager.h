#pragma once

#include "Atlas/src/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanFrameManager
	{
	public:
		VulkanFrameManager(
			const vk::raii::Device&       device,
			const uint32_t&               queueIndex,
			const std::vector<vk::Image>& swapChainImages,
			      uint32_t                framesInFlight
		);

		const uint32_t&                GetFramesInFlight()                              const { return m_FramesInFlight; }
		      vk::raii::CommandBuffer& GetCommandBuffer(uint32_t frameIndex)                  { return m_CommandBuffers           .at(frameIndex); }
		const vk::raii::Semaphore&     GetPresentCompleteSemaphore(uint32_t frameIndex) const { return m_PresentCompleteSemaphores.at(frameIndex); }
		const vk::raii::Semaphore&     GetRenderFinishedSemaphore(uint32_t imageIndex)  const { return m_RenderFinishedSemaphores .at(imageIndex); }
		const vk::raii::Fence&         GetInFlightFence(uint32_t frameIndex)            const { return m_InFlightFences           .at(frameIndex); }

		void RecreateRenderFinishedSemaphores(const std::vector<vk::Image>& swapChainImages);

	private:
		void CreateCommandPool   (const vk::raii::Device& device, const uint32_t&               queueIndex     );
		void CreateCommandBuffers(const vk::raii::Device& device);
		void CreateSyncObjects   (const vk::raii::Device& device, const std::vector<vk::Image>& swapChainImages);

		const uint32_t m_FramesInFlight;

		vk::raii::CommandPool m_CommandPool = nullptr;

		std::vector<vk::raii::CommandBuffer> m_CommandBuffers;
		std::vector<vk::raii::Semaphore>     m_PresentCompleteSemaphores;
		std::vector<vk::raii::Semaphore>     m_RenderFinishedSemaphores;
		std::vector<vk::raii::Fence>         m_InFlightFences;
	};
}
