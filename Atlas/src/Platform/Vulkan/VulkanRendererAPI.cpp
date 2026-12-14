#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanBuffer.h"
#include "Atlas/src/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Atlas/src/Platform/Vulkan/VulkanUtils.h"

namespace Atlas
{
	VulkanRendererAPI::VulkanRendererAPI()
	{
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&       device                 = context.GetDevice();
        const uint32_t&               queueIndex             = context.GetQueueIndex();
        const vk::SurfaceFormatKHR&   swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const std::vector<vk::Image>& swapChainImages        = context.GetSwapChainImages();
        const vk::Extent2D&           swapChainExtent        = context.GetSwapChainExtent();

        uint32_t framesInFlight = 2;

        VulkanDescriptorPoolConfig poolConfig;
        poolConfig.maxSets = framesInFlight;
        poolConfig.poolSizes = {
            { vk::DescriptorType::eUniformBuffer,        framesInFlight },
            { vk::DescriptorType::eCombinedImageSampler, framesInFlight * 32 } // TODO: Link with max capabilities in Renderer
        };

        m_DescriptorAllocator = std::make_unique<VulkanDescriptorAllocator>(device, poolConfig);
        m_FrameManager        = std::make_unique<VulkanFrameManager>(device, queueIndex, swapChainImages, framesInFlight);
    }

    void* VulkanRendererAPI::GetFramebuffer() const
    {
        return m_Framebuffer;
    }

    void VulkanRendererAPI::SetFramebuffer(void* framebuffer)
    {
        m_Framebuffer = framebuffer;
    }

    void VulkanRendererAPI::BeginGraphicsRenderingPass()
    {
        BeginFrame();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});
    }

    void VulkanRendererAPI::BindGraphicsPipeline(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor, uint32_t width, uint32_t height)
    {
        const auto& vkGraphicsPipeline = static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline);
        const auto& vkDescriptor       = static_cast<const VulkanDescriptor&>      (descriptor);

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetPipeline());
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(height), static_cast<float>(width), -static_cast<float>(height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), vk::Extent2D(width, height)));

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetLayout(), 0, *vkDescriptor.Get(m_FrameIndex), nullptr);
    }

    void VulkanRendererAPI::EndGraphicsRenderingPass()
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();
    }

    void VulkanRendererAPI::BeginImGuiRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        TransitionImageLayout(
            swapChainImages[m_ImageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView = swapChainImageViews[m_ImageIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = clearColor
        };

        vk::RenderingInfo renderingInfo = {
            .renderArea = {
                .offset = { 0, 0 },
                .extent = swapChainExtent
        },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachmentInfo
        };

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.beginRendering(renderingInfo);
    }

    void VulkanRendererAPI::EndImGuiRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        const std::vector<vk::Image>& swapChainImages = context.GetSwapChainImages();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionImageLayout(
            swapChainImages[m_ImageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe,
            vk::ImageAspectFlagBits::eColor
        );

        EndFrame();
    }

    void VulkanRendererAPI::BeginFrame()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&       device    = context.GetDevice();
        const vk::raii::SwapchainKHR& swapChain = context.GetSwapChain();

        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            ATLAS_CORE_CRITICAL("Failed to wait for fence!");
        }

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex), nullptr);
        m_ImageIndex = imageIndex;

        if (result == vk::Result::eErrorOutOfDateKHR)
        {
            context.RecreateSwapChain();
            return;
        }
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
        {
            assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
            ATLAS_CORE_CRITICAL("Failed to acquire swap chain image!");
        }

        device.resetFences(*m_FrameManager->GetInFlightFence(m_FrameIndex));

        m_FrameManager->GetCommandBuffer(m_FrameIndex).reset();
    }

    void VulkanRendererAPI::EndFrame()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Queue&        queue     = context.GetQueue();
        const vk::raii::SwapchainKHR& swapChain = context.GetSwapChain();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.end();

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

        if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR) || m_SwapchainResized)
        {
            m_SwapchainResized = false;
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

    void VulkanRendererAPI::WindowResized()
    {
        m_SwapchainResized = true;
    }

    void VulkanRendererAPI::TransitionImageLayout(
        const vk::Image&        image,
        vk::ImageLayout         oldLayout,
        vk::ImageLayout         newLayout,
        vk::AccessFlags2        srcAccessMask,
        vk::AccessFlags2        dstAccessMask,
        vk::PipelineStageFlags2 srcStageMask,
        vk::PipelineStageFlags2 dstStageMask,
        vk::ImageAspectFlags    imageAspectFlags)
    {
        vk::ImageMemoryBarrier2 barrier = {
            .srcStageMask        = srcStageMask,
            .srcAccessMask       = srcAccessMask,
            .dstStageMask        = dstStageMask,
            .dstAccessMask       = dstAccessMask,
            .oldLayout           = oldLayout,
            .newLayout           = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image               = image,
            .subresourceRange    = {
                   .aspectMask     = imageAspectFlags,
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

    void VulkanRendererAPI::DrawIndexed(
        const VertexBuffer& vertexBuffer,
        const IndexBuffer&  indexBuffer,
        uint32_t            indexCount)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        const auto& vkVertexBuffer = static_cast<const VulkanVertexBuffer&>(vertexBuffer).GetBuffer();
        const auto& vkIndexBuffer  = static_cast<const VulkanIndexBuffer&> (indexBuffer) .GetBuffer();

        commandBuffer.bindVertexBuffers(0, { *vkVertexBuffer }, { 0 });
        commandBuffer.bindIndexBuffer(*vkIndexBuffer, 0, vk::IndexType::eUint32);

        commandBuffer.drawIndexed(indexCount ? indexCount : indexBuffer.GetMaxCount(), 1, 0, 0, 0);
    }
}