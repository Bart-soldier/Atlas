#pragma once

#include "Atlas/Renderer/RendererAPI.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"
#include "Atlas/Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Atlas/Platform/Vulkan/VulkanFrameManager.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptor.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	class VulkanRendererAPI : public RendererAPI
	{
	public:
		VulkanRendererAPI();

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
		
		virtual void WaitIdle          () override;
		virtual void FramebufferResized() override;

		virtual void BeginRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) override;
		virtual void EndRenderingPass()   override;
		virtual void BeginEditorRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) override;
		virtual void EndEditorScenePass() override;
		virtual void SubmitEditorFrame(bool hasImGuiDrawData) override;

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
		VkImageView                          GetEditorViewportImageView() const { return static_cast<VkImageView>(*m_EditorViewportImageView); }
		VkSampler                            GetEditorViewportSampler() const { return static_cast<VkSampler>(*m_EditorViewportSampler); }
		bool                                 IsEditorFrameActive() const { return m_EditorFrameActive; }

	private:
		void StartRecordingCommandBuffer(
			const VulkanGraphicsPipeline&           graphicsPipeline,
			const VulkanDescriptor&                 descriptor,
			      uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages,
			const vk::Extent2D&                     swapChainExtent,
			const std::vector<vk::raii::ImageView>& swapChainImageViews);
		void StopRecordingCommandBuffer(
				  uint32_t                          imageIndex,
			const std::vector<vk::Image>&           swapChainImages);
		void CreateEditorViewport();
		void BeginEditorCommandBuffer(
			const VulkanGraphicsPipeline&           graphicsPipeline,
			const VulkanDescriptor&                 descriptor);
		void TransitionImageLayout(
			vk::Image                         image,
			vk::ImageLayout                   old_layout,
			vk::ImageLayout                   new_layout,
			vk::AccessFlags2                  src_access_mask,
			vk::AccessFlags2                  dst_access_mask,
			vk::PipelineStageFlags2           src_stage_mask,
			vk::PipelineStageFlags2           dst_stage_mask);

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

		uint32_t m_ImageIndex         = 0;
		uint32_t m_FrameIndex         = 0;
		bool     m_FrameBufferResized = false;

		void* m_ViewportTexture         = nullptr;
		void* m_ViewportImageViewHandle = nullptr;

		vk::raii::Image       m_EditorViewportImage       = nullptr;
		vk::raii::DeviceMemory m_EditorViewportMemory     = nullptr;
		vk::raii::ImageView   m_EditorViewportImageView   = nullptr;
		vk::raii::Sampler     m_EditorViewportSampler     = nullptr;
		vk::Extent2D          m_EditorViewportExtent;
		vk::ImageLayout       m_EditorViewportLayout = vk::ImageLayout::eUndefined;
		bool                  m_EditorFrameActive = false;
		bool                  m_RenderingActive = false;
	};
}
