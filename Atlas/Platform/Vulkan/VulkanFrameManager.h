#pragma once

#include "Atlas/Core/Base.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanFrameManager
	{
	public:
		VulkanFrameManager(
			const vk::raii::Device& device,
			uint32_t queueFamilyIndex,
			uint32_t framesInFlight,
			const std::vector<vk::Image>& swapChainImages);

		uint32_t GetFramesInFlight() const { return m_FramesInFlight; }

		vk::raii::CommandBuffer& GetCommandBuffer(uint32_t frameIndex) { return m_CommandBuffers.at(frameIndex); }
		const vk::raii::Semaphore& GetImageAvailableSemaphore(uint32_t frameIndex) const { return m_ImageAvailableSemaphores.at(frameIndex); }
		const vk::raii::Semaphore& GetRenderFinishedSemaphore(uint32_t imageIndex) const { return m_RenderFinishedSemaphores.at(imageIndex); }
		const vk::raii::Fence& GetInFlightFence(uint32_t frameIndex) const { return m_InFlightFences.at(frameIndex); }

		void RecreateRenderFinishedSemaphores(const std::vector<vk::Image>& swapChainImages);

	private:
		const uint32_t m_FramesInFlight;
		const vk::raii::Device& m_Device;
		vk::raii::CommandPool m_CommandPool = nullptr;
		std::vector<vk::raii::CommandBuffer> m_CommandBuffers;
		std::vector<vk::raii::Semaphore> m_ImageAvailableSemaphores;
		std::vector<vk::raii::Semaphore> m_RenderFinishedSemaphores;
		std::vector<vk::raii::Fence> m_InFlightFences;
	};
}
