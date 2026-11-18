#pragma once

#include "Atlas/Renderer/RendererAPI.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "Atlas/Renderer/Buffer.h"

namespace Atlas
{
	class VulkanRendererAPI : public RendererAPI
	{
	public:
		VulkanRendererAPI();

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
		
		virtual void WaitIdle          () override;
		virtual void FramebufferResized() override;

		virtual void BeginRenderPass() override;
		virtual void EndRenderPass()   override;

		virtual void Draw(
			const std::shared_ptr<VertexBuffer>& vertexBuffer,
			const std::shared_ptr<IndexBuffer> & indexBuffer) override;
	
	private:
		void CreateGraphicsPipeline(const vk::raii::Device& device, const vk::SurfaceFormatKHR&   swapChainSurfaceFormat);
		void CreateCommandPool     (const vk::raii::Device& device, const uint32_t&               queueIndex            );
		void CreateCommandBuffers  (const vk::raii::Device& device);
		void CreateSyncObjects     (const vk::raii::Device& device, const std::vector<vk::Image>& swapChainImages       );
		
		void StartRecordingCommandBuffer(
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages,
			const vk::Extent2D&                     swapChainExtent,
			const std::vector<vk::raii::ImageView>& swapChainImageViews);
		void StopRecordingCommandBuffer(
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages);

		[[nodiscard]] vk::raii::ShaderModule CreateShaderModule(const std::vector<char>& code, const vk::raii::Device& device) const;
		void TransitionImageLayout(
			const std::vector<vk::Image>& swapChainImages,
			uint32_t                      imageIndex,
			vk::ImageLayout               old_layout,
			vk::ImageLayout               new_layout,
			vk::AccessFlags2              src_access_mask,
			vk::AccessFlags2              dst_access_mask,
			vk::PipelineStageFlags2       src_stage_mask,
			vk::PipelineStageFlags2       dst_stage_mask);

		vk::raii::PipelineLayout m_PipelineLayout   = nullptr;
		vk::raii::Pipeline       m_GraphicsPipeline = nullptr;
		vk::raii::CommandPool    m_CommandPool      = nullptr;

		std::vector<vk::raii::CommandBuffer>  m_CommandBuffers;
		std::vector<vk::raii::Semaphore>      m_PresentCompleteSemaphores;
		std::vector<vk::raii::Semaphore>      m_RenderFinishedSemaphores;
		std::vector<vk::raii::Fence>          m_InFlightFences;

		const int m_MaxFramesInFlight;

		uint32_t m_ImageIndex         = 0;
		uint32_t m_FrameIndex         = 0;
		bool     m_FrameBufferResized = false;
	};
}
