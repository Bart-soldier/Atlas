#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	VulkanRendererAPI::VulkanRendererAPI()
	{
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&       device                 = context.GetDevice();
        const uint32_t&               queueIndex             = context.GetQueueIndex();
        const vk::SurfaceFormatKHR&   swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const std::vector<vk::Image>& swapChainImages        = context.GetSwapChainImages();

        m_DescriptorAllocator = std::make_unique<VulkanDescriptorAllocator>(device);
        m_FrameManager        = std::make_unique<VulkanFrameManager>(device, queueIndex, swapChainImages, 2);
    }

    void VulkanRendererAPI::CreateGlobalDescriptors(const std::vector<std::reference_wrapper<const UniformBuffer>>& uniformBuffers)
    {
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

        std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
        layoutBindings.reserve(uniformBuffers.size());

        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(uniformBuffer.get());

            layoutBindings.push_back(vkUniformBuffer.GetLayoutBinding());
        }

        vk::DescriptorSetLayoutCreateInfo layoutInfo {
			.bindingCount = static_cast<uint32_t>(layoutBindings.size()),
			.pBindings    = layoutBindings.data()
		};
        m_DescriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);

        m_DescriptorSets = std::make_unique<VulkanDescriptorSet>(
            device,
            *m_DescriptorAllocator,
            m_DescriptorSetLayout,
            GetFramesInFlight()
        );

        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(uniformBuffer.get());

            for (size_t i = 0; i < GetFramesInFlight(); i++)
            {
                m_DescriptorSets->WriteDescriptorSet(
                    device,
                    static_cast<uint32_t>(i),
                    vkUniformBuffer.GetBinding(),
                    vkUniformBuffer.GetBuffer(i),
                    vkUniformBuffer.GetSize()
                );
            }
        }
    }

    void* VulkanRendererAPI::GetViewportTexture() const
    {
        return m_ViewportTexture;
    }

    void* VulkanRendererAPI::GetViewportImageView() const
    {
        return m_ViewportImageViewHandle;
    }

    void VulkanRendererAPI::SetViewportTexture(void* texture)
    {
        m_ViewportTexture = texture;
    }

	void VulkanRendererAPI::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
	{
	}

    void VulkanRendererAPI::BeginRenderingPass(const GraphicsPipeline& graphicsPipeline, const UniformBuffer& uniformBuffer)
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        const auto& vkGraphicsPipeline = static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline);
        const auto& vkUniformBuffer    = static_cast<const VulkanUniformBuffer&>   (uniformBuffer);

        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to wait for fence!");
        }

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex), nullptr);
        m_ImageIndex = imageIndex;
        m_ViewportImageViewHandle = reinterpret_cast<void*>(static_cast<VkImageView>(*swapChainImageViews[m_ImageIndex]));

        if (result == vk::Result::eErrorOutOfDateKHR)
        {
            context.RecreateSwapChain();
            return;
        }
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
        {
            assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        device.resetFences(*m_FrameManager->GetInFlightFence(m_FrameIndex));

        m_FrameManager->GetCommandBuffer(m_FrameIndex).reset();

        StartRecordingCommandBuffer(
            vkGraphicsPipeline,
            m_ImageIndex,
            swapChainImages,
            swapChainExtent,
            swapChainImageViews,
            vkUniformBuffer);
    }

    void VulkanRendererAPI::EndRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();

        StopRecordingCommandBuffer(m_ImageIndex, swapChainImages);

        vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);

        const vk::SubmitInfo submitInfo{
            .waitSemaphoreCount   = 1,
            .pWaitSemaphores      = &*m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex),
            .pWaitDstStageMask    = &waitDestinationStageMask,
            .commandBufferCount   = 1,
            .pCommandBuffers      = &*m_FrameManager->GetCommandBuffer(m_FrameIndex),
            .signalSemaphoreCount = 1,
            .pSignalSemaphores    = &*m_FrameManager->GetRenderFinishedSemaphore(m_ImageIndex)
        };

        queue.submit(submitInfo, *m_FrameManager->GetInFlightFence(m_FrameIndex));

        const vk::PresentInfoKHR presentInfoKHR{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores    = &*m_FrameManager->GetRenderFinishedSemaphore(m_ImageIndex),
            .swapchainCount     = 1,
            .pSwapchains        = &*swapChain,
            .pImageIndices      = &m_ImageIndex
        };

        vk::Result result = queue.presentKHR(presentInfoKHR);

        if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR) || m_FrameBufferResized)
        {
            m_FrameBufferResized = false;
            context.RecreateSwapChain();
        }
        else
        {
            // There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
            assert(result == vk::Result::eSuccess);
        }

        switch (result)
        {
        case vk::Result::eSuccess:
            break;
        case vk::Result::eSuboptimalKHR:
            std::cout << "vk::Queue::presentKHR returned vk::Result::eSuboptimalKHR !\n";
            break;
        default:
            break;        // an unexpected result is returned!
        }

        m_FrameIndex = (m_FrameIndex + 1) % m_FrameManager->GetFramesInFlight();
    }

    void VulkanRendererAPI::WaitIdle()
    {
        const vk::raii::Device& device = (static_cast<const VulkanContext&>(Renderer::GetGraphicsContext())).GetDevice();
        
        device.waitIdle();
    }

    void VulkanRendererAPI::FramebufferResized()
    {
        m_FrameBufferResized = true;
    }

    void VulkanRendererAPI::StartRecordingCommandBuffer(
        const VulkanGraphicsPipeline&           graphicsPipeline,
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages,
        const vk::Extent2D&                     swapChainExtent,
        const std::vector<vk::raii::ImageView>& swapChainImageViews,
        const VulkanUniformBuffer&              uniformBuffer)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});

        TransitionImageLayout(
            swapChainImages,
            imageIndex,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},                                                  // srcAccessMask (no need to wait for previous operations)
            vk::AccessFlagBits2::eColorAttachmentWrite,          // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
            vk::PipelineStageFlagBits2::eColorAttachmentOutput   // dstStage
        );

        vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView   = swapChainImageViews[imageIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eStore,
            .clearValue  = clearColor
        };

        vk::RenderingInfo renderingInfo = {
            .renderArea = {
                .offset = { 0, 0 },
                .extent = swapChainExtent
        },
            .layerCount           = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments    = &attachmentInfo
        };

        commandBuffer.beginRendering(renderingInfo);
        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, graphicsPipeline.GetPipeline());
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(swapChainExtent.height), static_cast<float>(swapChainExtent.width), -static_cast<float>(swapChainExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), swapChainExtent));

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, graphicsPipeline.GetLayout(), 0, *m_DescriptorSets->Get(m_FrameIndex), nullptr);
    }

    void VulkanRendererAPI::StopRecordingCommandBuffer(
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionImageLayout(
            swapChainImages,
            imageIndex,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,                // srcAccessMask
            {},                                                        // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,        // srcStage
            vk::PipelineStageFlagBits2::eBottomOfPipe                  // dstStage
        );

        commandBuffer.end();
    }

    void VulkanRendererAPI::TransitionImageLayout(
        const std::vector<vk::Image>& swapChainImages,
        uint32_t                      imageIndex,
        vk::ImageLayout               old_layout,
        vk::ImageLayout               new_layout,
        vk::AccessFlags2              src_access_mask,
        vk::AccessFlags2              dst_access_mask,
        vk::PipelineStageFlags2       src_stage_mask,
        vk::PipelineStageFlags2       dst_stage_mask)
    {
        vk::ImageMemoryBarrier2 barrier = {
            .srcStageMask        = src_stage_mask,
            .srcAccessMask       = src_access_mask,
            .dstStageMask        = dst_stage_mask,
            .dstAccessMask       = dst_access_mask,
            .oldLayout           = old_layout,
            .newLayout           = new_layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image               = swapChainImages[imageIndex],
            .subresourceRange    = {
                   .aspectMask     = vk::ImageAspectFlagBits::eColor,
                   .baseMipLevel   = 0,
                   .levelCount     = 1,
                   .baseArrayLayer = 0,
                   .layerCount     = 1}
        };

        vk::DependencyInfo dependency_info = {
            .dependencyFlags         = {},
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers    = &barrier
        };

        m_FrameManager->GetCommandBuffer(m_FrameIndex).pipelineBarrier2(dependency_info);
    }

    void VulkanRendererAPI::Draw(
        const VertexBuffer& vertexBuffer,
        const IndexBuffer&  indexBuffer)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        const auto& vkVertexBuffer = static_cast<const VulkanVertexBuffer&>(vertexBuffer).GetBuffer();
        const auto& vkIndexBuffer  = static_cast<const VulkanIndexBuffer&> (indexBuffer) .GetBuffer();

        commandBuffer.bindVertexBuffers(0, { *vkVertexBuffer }, { 0 });
        commandBuffer.bindIndexBuffer(*vkIndexBuffer, 0, vk::IndexType::eUint32);

        commandBuffer.drawIndexed(indexBuffer.GetMaxCount(), 1, 0, 0, 0);
    }
}