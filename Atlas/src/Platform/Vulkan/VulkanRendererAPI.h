#pragma once

#include "Atlas/src/Renderer/RendererAPI.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "Atlas/src/Renderer/Buffer.h"
#include "Atlas/src/Renderer/UniformBuffer.h"

#include "Atlas/src/Platform/Vulkan/VulkanDescriptorAllocator.h"
#include "Atlas/src/Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Atlas/src/Platform/Vulkan/VulkanFrameManager.h"
#include "Atlas/src/Platform/Vulkan/VulkanDescriptor.h"
#include "Atlas/src/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	class VulkanRendererAPI : public RendererAPI
	{
	public:
		VulkanRendererAPI();

		virtual bool  ResizeFramebuffer(uint32_t width, uint32_t height)       override;
		virtual void* GetFramebuffer()                                   const override;
		virtual void  SetFramebuffer(void* framebuffer)                        override;

		virtual void RequestEntityReadback(int32_t x, int32_t y, std::function<void(int32_t)> onComplete = nullptr) override;
		
		virtual void WaitIdle()      override;
		virtual void WindowResized() override;

		virtual void BeginGraphicsRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) override;
		virtual void EndGraphicsRenderingPass()                                                                         override;
		virtual void BeginImGuiRenderingPass()                                                                          override;
		virtual void EndImGuiRenderingPass()                                                                            override;

		virtual void DrawIndexed(
			const VertexBuffer& vertexBuffer,
			const IndexBuffer&  indexBuffer,
			uint32_t            indexCount) override;

		const uint32_t                       GetFramesInFlight      () const { return  m_FrameManager->GetFramesInFlight(); }
		const uint32_t                       GetFrameIndex          () const { return  m_FrameIndex; }
		vk::CommandBuffer                    GetCurrentCommandBuffer() const { return *m_FrameManager->GetCommandBuffer(m_FrameIndex); }
		VulkanDescriptorAllocator&           GetDescriptorAllocator ()       { return *m_DescriptorAllocator; }

		// TODO: Create framebuffer class?
		const std::vector<vk::raii::ImageView>& GetFramebufferColorImageViews() const { return m_FramebufferColorImageViews; }

	private:
		void CreateFramebuffers();
		void RecreateFramebuffers();

		void BeginFrame();
		void EndFrame();

		void TransitionImageLayout(
			const vk::Image&        image,
			vk::ImageLayout         oldLayout,
			vk::ImageLayout         newLayout,
			vk::AccessFlags2        srcAccessMask,
			vk::AccessFlags2        dstAccessMask,
			vk::PipelineStageFlags2 srcStageMask,
			vk::PipelineStageFlags2 dstStageMask,
			vk::ImageAspectFlags    imageAspectFlags);

		std::unique_ptr<VulkanFrameManager>        m_FrameManager;
		std::unique_ptr<VulkanDescriptorAllocator> m_DescriptorAllocator;

		uint32_t m_ImageIndex         = 0;
		uint32_t m_FrameIndex         = 0;
		bool     m_SwapchainResized = false;

		// TODO: Create framebuffer class?
		vk::Extent2D m_FramebufferExtent;
		bool         m_FramebufferResized = false;
		void*        m_Framebuffer        = nullptr;

		std::vector<vk::raii::Image>        m_FramebufferColorImages;
		std::vector<vk::raii::DeviceMemory> m_FramebufferColorMemories;
		std::vector<vk::raii::ImageView>    m_FramebufferColorImageViews;

		std::vector<vk::raii::Image>        m_FramebufferEntityImages;
		std::vector<vk::raii::DeviceMemory> m_FramebufferEntityMemories;
		std::vector<vk::raii::ImageView>    m_FramebufferEntityImageViews;

		std::vector<vk::raii::Image>        m_FramebufferDepthImages;
		std::vector<vk::raii::DeviceMemory> m_FramebufferDepthMemories;
		std::vector<vk::raii::ImageView>    m_FramebufferDepthImageViews;

		void CreateEntityStagingBuffers();

		std::vector<vk::raii::Buffer>       m_EntityStagingBuffers;
		std::vector<vk::raii::DeviceMemory> m_EntityStagingMemories;

		struct EntityReadbackRequest
		{
			int32_t                      x = 0;
			int32_t                      y = 0;
			std::function<void(int32_t)> onComplete = nullptr;
			bool                         requested  = false;
			bool                         completed  = false;
		};

		std::vector<EntityReadbackRequest> m_EntityReadbacks;
	};
}
