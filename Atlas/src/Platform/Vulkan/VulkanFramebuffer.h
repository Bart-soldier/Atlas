#pragma once

#include "Atlas/src/Renderer/Framebuffer.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanFramebuffer : public Framebuffer
	{
	public:
		VulkanFramebuffer(const FramebufferSpecification& spec);
		virtual ~VulkanFramebuffer();

		void Invalidate();

		virtual void Resize(uint32_t width, uint32_t height) override;

		virtual void RequestPixelRead(uint32_t attachmentIndex, int x, int y, std::function<void(const PixelValue&)> callback = nullptr) override;

		//virtual void CopyColor(Ref<Framebuffer> framebuffer) override;
		//virtual void CopyDepth(Ref<Framebuffer> framebuffer) override;
		//virtual void ClearAttachment(uint32_t attachmentIndex, int value) override;

		//virtual void EnableColorAttachment(uint32_t attachmentIndex)                           override;
		//virtual void EnableColorAttachments(std::initializer_list<uint32_t> attachmentIndices) override;
		//virtual void EnableAllColorAttachments()                                               override;

		virtual void EnableAllAttachments()  override;
		virtual void DisableAllAttachments() override;

		//virtual uint32_t GetRendererID() const override { ATLAS_CORE_ASSERT(m_RendererID != 0); return m_RendererID; };
		virtual void* GetColorAttachmentRendererID(uint32_t index = 0) override;
		//virtual uint32_t GetDepthAttachmentRendererID() const override { ATLAS_CORE_ASSERT(m_DepthAttachment != 0); return m_DepthAttachment; }

		virtual const FramebufferSpecification& GetSpecification() const override { return m_Specification; }
	
	private:
		void Init(uint32_t width, uint32_t height);
		void Reset();

		void HandlePixelReadRequested(const vk::CommandBuffer& commandBuffer, uint32_t attachmentIndex, uint32_t frameIndex);
		void HandlePixelReadCompleted(                                        uint32_t attachmentIndex, uint32_t frameIndex);

		static PixelValue UnpackToPixelValue(FramebufferTextureFormat format, const void* data);

		void CreateImGuiTextures();
		void RemoveImGuiTextures();

		FramebufferSpecification m_Specification;
		std::vector<FramebufferTextureSpecification> m_ColorAttachmentSpecifications;
		FramebufferTextureSpecification              m_DepthAttachmentSpecification;

		// [AttachmentIndex][FrameIndex]
		std::vector<std::vector<vk::raii::Image>>        m_FramebufferColorImages;
		std::vector<std::vector<vk::raii::DeviceMemory>> m_FramebufferColorMemories;
		std::vector<std::vector<vk::raii::ImageView>>    m_FramebufferColorImageViews;

		// [FrameIndex]
		std::vector<vk::raii::Image>        m_FramebufferDepthImage;
		std::vector<vk::raii::DeviceMemory> m_FramebufferDepthMemory;
		std::vector<vk::raii::ImageView>    m_FramebufferDepthImageView;

		// [AttachmentIndex][FrameIndex]
		std::unordered_map<uint32_t, std::vector<vk::raii::Buffer>>       m_FramebufferStagingBuffers;
		std::unordered_map<uint32_t, std::vector<vk::raii::DeviceMemory>> m_FramebufferStagingMemories;

		struct PixelReadRequest
		{
			int32_t                                x         = 0;
			int32_t                                y         = 0;
			std::function<void(const PixelValue&)> callback  = nullptr;
			bool                                   requested = false;
			bool                                   completed = false;
		};
		// [AttachmentIndex][FrameIndex] ; tied to FramebufferTextureSpecification::CPUReadable
		std::unordered_map<uint32_t, std::vector<PixelReadRequest>> m_PixelReadRequests;

		// [AttachmentIndex][FrameIndex] ; tied to FramebufferTextureSpecification::ImGuiPresentable
		std::unordered_map<uint32_t, std::vector<VkDescriptorSet>> m_ImGuiTextures;
		bool m_ImGuiTexturesInitialized = false;

		bool m_FramebufferResized = false;
		std::pair<uint32_t, uint32_t> m_FramebufferNewSize = { 0, 0 };
	};
}