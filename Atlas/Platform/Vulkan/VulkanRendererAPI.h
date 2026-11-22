#pragma once

#include "Atlas/Renderer/RendererAPI.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"
#include "Atlas/Platform/Vulkan/VulkanPipeline.h"
#include "Atlas/Platform/Vulkan/VulkanFrameManager.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorSet.h"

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
		virtual void EndSceneRenderPass() override;
		virtual void BeginImGuiRenderPass() override;
		virtual void EndRenderPass()   override;
		virtual void* GetViewportTexture() const override;
		virtual void* GetViewportImageView() const override;
		virtual void SetViewportTexture(void* texture) override;

		virtual void Draw(
			const std::shared_ptr<VertexBuffer> & vertexBuffer,
			const std::shared_ptr<IndexBuffer>  & indexBuffer,
			const std::shared_ptr<UniformBuffer>& uniformBuffer) override;

		const uint32_t                       GetMaxFramesInFlight()   const { return m_FrameManager->GetFramesInFlight(); }
		const uint32_t                       GetFrameIndex()          const { return m_FrameIndex; }
		vk::CommandBuffer                    GetCurrentCommandBuffer() const { return *m_FrameManager->GetCommandBuffer(m_FrameIndex); }
		VulkanDescriptorAllocator&            GetDescriptorAllocator()       { return *m_DescriptorAllocator; }
		const vk::raii::DescriptorSetLayout& GetDescriptorSetLayout() const { return m_DescriptorSetLayout->GetLayout(); }
	
	private:
		void CreateDescriptorSetLayout(const vk::raii::Device& device);
		
		void StartRecordingCommandBuffer(
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages,
			const vk::Extent2D&                     swapChainExtent,
			const std::vector<vk::raii::ImageView>& swapChainImageViews);
		void StopRecordingCommandBuffer(
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages);

		void TransitionImageLayout(
			const std::vector<vk::Image>& swapChainImages,
			uint32_t                      imageIndex,
			vk::ImageLayout               old_layout,
			vk::ImageLayout               new_layout,
			vk::AccessFlags2              src_access_mask,
			vk::AccessFlags2              dst_access_mask,
			vk::PipelineStageFlags2       src_stage_mask,
			vk::PipelineStageFlags2       dst_stage_mask);
		void TransitionImageLayout(
			vk::Image                      image,
			vk::ImageLayout                oldLayout,
			vk::ImageLayout                newLayout,
			vk::AccessFlags2               srcAccess,
			vk::AccessFlags2               dstAccess,
			vk::PipelineStageFlags2        srcStage,
			vk::PipelineStageFlags2        dstStage);
		void RecreateSwapchainResources();
		void CreateViewportResources();
		void DestroyViewportResources();
		void TransitionViewportImage(vk::ImageLayout oldLayout, vk::ImageLayout newLayout);

		std::unique_ptr<VulkanDescriptorSetLayout> m_DescriptorSetLayout;
		std::unique_ptr<VulkanPipeline> m_GraphicsPipeline;
		std::unique_ptr<VulkanDescriptorAllocator> m_DescriptorAllocator;
		std::unique_ptr<VulkanFrameManager> m_FrameManager;

		const uint32_t m_MaxFramesInFlight;

		uint32_t m_ImageIndex         = 0;
		uint32_t m_FrameIndex         = 0;
		bool     m_FrameActive        = false;
		bool     m_FrameBufferResized = false;
		std::vector<vk::Fence> m_ImagesInFlight;
		vk::raii::Image m_ViewportImage = nullptr;
		vk::raii::DeviceMemory m_ViewportImageMemory = nullptr;
		vk::raii::ImageView m_ViewportImageView = nullptr;
		vk::raii::Sampler m_ViewportSampler = nullptr;
		vk::ImageLayout m_ViewportImageLayout = vk::ImageLayout::eUndefined;
		void* m_ViewportTexture = nullptr;
		void* m_ViewportImageViewHandle = nullptr;
	};
}
