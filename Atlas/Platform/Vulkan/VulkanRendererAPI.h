#pragma once

#include "Atlas/Renderer/RendererAPI.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"
#include "Atlas/Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Atlas/Platform/Vulkan/VulkanFrameManager.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorSet.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	class VulkanRendererAPI : public RendererAPI
	{
	public:
		VulkanRendererAPI();

		virtual void CreateGlobalDescriptors(const std::vector<std::reference_wrapper<const UniformBuffer>>& uniformBuffers) override;
		
		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
		
		virtual void WaitIdle          () override;
		virtual void FramebufferResized() override;

		virtual void BeginRenderingPass(const GraphicsPipeline& graphicsPipeline, const UniformBuffer& uniformBuffer) override;
		virtual void EndRenderingPass()   override;

		virtual void* GetViewportTexture  () const        override;
		virtual void* GetViewportImageView() const        override;
		virtual void  SetViewportTexture  (void* texture) override;

		virtual void Draw(
			const VertexBuffer& vertexBuffer,
			const IndexBuffer&  indexBuffer) override;

		const uint32_t                       GetFramesInFlight      () const { return  m_FrameManager->GetFramesInFlight(); }
		const uint32_t                       GetFrameIndex          () const { return  m_FrameIndex; }
		vk::CommandBuffer                    GetCurrentCommandBuffer() const { return *m_FrameManager->GetCommandBuffer(m_FrameIndex); }
		VulkanDescriptorAllocator&           GetDescriptorAllocator ()       { return *m_DescriptorAllocator; }
		const vk::raii::DescriptorSetLayout& GetDescriptorSetLayout () const { return  m_DescriptorSetLayout; }

	private:
		void StartRecordingCommandBuffer(
			const VulkanGraphicsPipeline&           graphicsPipeline,
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages,
			const vk::Extent2D&                     swapChainExtent,
			const std::vector<vk::raii::ImageView>& swapChainImageViews,
			const VulkanUniformBuffer&              uniformBuffer);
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

		std::unique_ptr<VulkanFrameManager>        m_FrameManager;
		std::unique_ptr<VulkanDescriptorAllocator> m_DescriptorAllocator;

		vk::raii::DescriptorSetLayout m_DescriptorSetLayout = nullptr;
		std::unique_ptr<VulkanDescriptorSet> m_DescriptorSets;

		uint32_t m_ImageIndex         = 0;
		uint32_t m_FrameIndex         = 0;
		bool     m_FrameBufferResized = false;

		void* m_ViewportTexture         = nullptr;
		void* m_ViewportImageViewHandle = nullptr;
	};
}
