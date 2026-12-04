#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanUtils.h"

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

        m_FramebufferExtent = vk::Extent2D{ swapChainExtent.width, swapChainExtent.height };
        m_FramebufferResized = true;
    }

    void VulkanRendererAPI::CreateFramebuffers()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        const vk::raii::Device&     device                 = context.GetDevice();
        const vk::SurfaceFormatKHR& swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();

        uint32_t framesInFlight = m_FrameManager->GetFramesInFlight();

        m_FramebufferColorImages    .clear();
        m_FramebufferColorMemories  .clear();
        m_FramebufferColorImageViews.clear();

        m_FramebufferColorImages    .reserve(framesInFlight);
        m_FramebufferColorMemories  .reserve(framesInFlight);
        m_FramebufferColorImageViews.reserve(framesInFlight);

        for (uint32_t i = 0; i < framesInFlight; ++i)
        {
            vk::ImageCreateInfo imageInfo{
                .imageType     = vk::ImageType::e2D,
                .format        = swapChainSurfaceFormat.format,
                .extent        = { m_FramebufferExtent.width, m_FramebufferExtent.height, 1 },
                .mipLevels     = 1,
                .arrayLayers   = 1,
                .samples       = vk::SampleCountFlagBits::e1,
                .tiling        = vk::ImageTiling::eOptimal,
                .usage         = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled,
                .sharingMode   = vk::SharingMode::eExclusive,
                .initialLayout = vk::ImageLayout::eUndefined
            };

            m_FramebufferColorImages.emplace_back(device, imageInfo);

            vk::MemoryRequirements memReqs = m_FramebufferColorImages[i].getMemoryRequirements();
            vk::MemoryAllocateInfo allocInfo{
                .allocationSize  = memReqs.size,
                .memoryTypeIndex = Utils::FindMemoryType(memReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
            };

            m_FramebufferColorMemories.emplace_back(device, allocInfo);
            m_FramebufferColorImages[i].bindMemory(*m_FramebufferColorMemories[i], 0);

            vk::ImageViewCreateInfo viewInfo{
                .image            = *m_FramebufferColorImages[i],
                .viewType         = vk::ImageViewType::e2D,
                .format           = swapChainSurfaceFormat.format,
                .subresourceRange = {
                    .aspectMask     = vk::ImageAspectFlagBits::eColor,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            m_FramebufferColorImageViews.emplace_back(device, viewInfo);
        }
    }

    void VulkanRendererAPI::RecreateFramebuffers()
    {
        WaitIdle();
        CreateFramebuffers();
    }

    void* VulkanRendererAPI::GetViewportTexture() const
    {
        return m_FramebufferTexture;
    }

    void* VulkanRendererAPI::GetViewportImageView() const
    {
        return m_FramebufferImageViewHandle;
    }

    void VulkanRendererAPI::SetViewportTexture(void* texture)
    {
        m_FramebufferTexture = texture;
    }

    bool VulkanRendererAPI::ResizeFramebuffer(uint32_t width, uint32_t height)
    {
        bool resized = false;

        // Zero sized framebuffer is invalid
        if (width > 0.0f && height > 0.0f && (m_FramebufferExtent.width != width || m_FramebufferExtent.height != height))
        {
            resized = true;

            m_FramebufferExtent = vk::Extent2D{ width, height };
            m_FramebufferResized = resized;

        }

        return resized;
    }

    void VulkanRendererAPI::BeginRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor)
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        const auto& vkGraphicsPipeline = static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline);
        const auto& vkDescriptor       = static_cast<const VulkanDescriptor&>      (descriptor);

        if (m_FramebufferResized)
        {
            RecreateFramebuffers();
            m_FramebufferResized = false;
        }

        // Frame setup
        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to wait for fence!");
        }

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex), nullptr);
        m_ImageIndex = imageIndex;
        m_FramebufferImageViewHandle = reinterpret_cast<void*>(static_cast<VkImageView>(*m_FramebufferColorImageViews[m_FrameIndex]));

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
        // End frame setup


        //StartRecordingCommandBuffer(
        //    vkGraphicsPipeline,
        //    vkDescriptor,
        //    m_ImageIndex,
        //    swapChainImages,
        //    swapChainExtent,
        //    swapChainImageViews);

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});

        TransitionImageLayout(
            *m_FramebufferColorImages[m_FrameIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},                                                  // srcAccessMask (no need to wait for previous operations)
            vk::AccessFlagBits2::eColorAttachmentWrite,          // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
            vk::PipelineStageFlagBits2::eColorAttachmentOutput   // dstStage
        );

        vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView   = *m_FramebufferColorImageViews[m_FrameIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eStore,
            .clearValue  = clearColor
        };

        vk::RenderingInfo renderingInfo = {
            .renderArea = {
                .offset = { 0, 0 },
                .extent = m_FramebufferExtent
        },
            .layerCount           = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments    = &attachmentInfo
        };

        commandBuffer.beginRendering(renderingInfo);
        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetPipeline());
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(m_FramebufferExtent.height), static_cast<float>(m_FramebufferExtent.width), -static_cast<float>(m_FramebufferExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), m_FramebufferExtent));

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetLayout(), 0, *vkDescriptor.Get(m_FrameIndex), nullptr);
    }

    void VulkanRendererAPI::EndRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionImageLayout(
            *m_FramebufferColorImages[m_FrameIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::eShaderReadOnlyOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,                // srcAccessMask
            vk::AccessFlagBits2::eShaderRead,                          // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,        // srcStage
            vk::PipelineStageFlagBits2::eFragmentShader                // dstStage
        );
    }

    void VulkanRendererAPI::BeginImGuiRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        TransitionImageLayout(
            swapChainImages[m_ImageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},                                                  // srcAccessMask (no need to wait for previous operations)
            vk::AccessFlagBits2::eColorAttachmentWrite,          // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
            vk::PipelineStageFlagBits2::eColorAttachmentOutput   // dstStage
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

        commandBuffer.beginRendering(renderingInfo);
    }

    void VulkanRendererAPI::EndImGuiRenderingPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionImageLayout(
            swapChainImages[m_ImageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,                // srcAccessMask
            {},                                                        // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,        // srcStage
            vk::PipelineStageFlagBits2::eBottomOfPipe                  // dstStage
        );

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

    void VulkanRendererAPI::FramebufferResized()
    {
        m_SwapchainResized = true;
    }

    void VulkanRendererAPI::TransitionImageLayout(
        const vk::Image&              image,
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
            .image               = image,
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