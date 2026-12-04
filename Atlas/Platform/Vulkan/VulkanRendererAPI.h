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
		virtual void EndRenderingPass() override;
		virtual void BeginImGuiRenderingPass() override;
		virtual void EndImGuiRenderingPass() override;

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
		const std::vector<vk::raii::ImageView>& GetOffscreenColorImageViews() const { return m_OffscreenColorImageViews; }

	private:
		void CreateOffscreenResources(uint32_t width, uint32_t height);
		void RecreateOffscreenResources(uint32_t width, uint32_t height);

		void TransitionImageLayout(
			const vk::Image&              image,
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

		vk::Format   m_OffscreenColorFormat = vk::Format::eB8G8R8A8Unorm; // Match your graphics pipeline color format
		vk::Extent2D m_ViewportExtent = { 1280, 720 };
		bool         m_ViewportResized = false;

		std::vector<vk::raii::Image>        m_OffscreenColorImages;
		std::vector<vk::raii::DeviceMemory> m_OffscreenColorMemories;
		std::vector<vk::raii::ImageView>    m_OffscreenColorImageViews;

		void* m_ViewportTexture         = nullptr;
		void* m_ViewportImageViewHandle = nullptr;
	};
}
