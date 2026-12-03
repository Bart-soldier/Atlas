#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanUtils.h"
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

        uint32_t framesInFlight = 2;

        VulkanDescriptorPoolConfig poolConfig;
        poolConfig.maxSets = framesInFlight;
        poolConfig.poolSizes = {
            { vk::DescriptorType::eUniformBuffer,        framesInFlight },
            { vk::DescriptorType::eCombinedImageSampler, framesInFlight * 32 } // TODO: Link with max capabilities in Renderer
        };

        m_DescriptorAllocator = std::make_unique<VulkanDescriptorAllocator>(device, poolConfig);
        m_FrameManager        = std::make_unique<VulkanFrameManager>(device, queueIndex, swapChainImages, framesInFlight);
        CreateEditorViewport();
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
            vkDescriptor,
            m_ImageIndex,
            swapChainImages,
            swapChainExtent,
            swapChainImageViews);
        m_RenderingActive = true;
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
        m_RenderingActive = false;
    }

    void VulkanRendererAPI::BeginEditorRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor)
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        const vk::raii::Device& device = context.GetDevice();
        const auto& swapChain = context.GetSwapChain();

        if (m_EditorViewportExtent != context.GetSwapChainExtent())
        {
            device.waitIdle();
            CreateEditorViewport();
        }

        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
            throw std::runtime_error("failed to wait for editor frame fence!");

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex), nullptr);
        m_ImageIndex = imageIndex;
        if (result == vk::Result::eErrorOutOfDateKHR)
        {
            context.RecreateSwapChain();
            return;
        }
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
            throw std::runtime_error("failed to acquire editor swap chain image!");

        device.resetFences(*m_FrameManager->GetInFlightFence(m_FrameIndex));
        m_FrameManager->GetCommandBuffer(m_FrameIndex).reset();
        m_EditorFrameActive = true;
        m_ViewportImageViewHandle = reinterpret_cast<void*>(GetEditorViewportImageView());

        BeginEditorCommandBuffer(
            static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline),
            static_cast<const VulkanDescriptor&>(descriptor));
        m_RenderingActive = true;
    }

    void VulkanRendererAPI::EndEditorScenePass()
    {
        if (!m_EditorFrameActive || !m_RenderingActive)
            return;

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();
        m_RenderingActive = false;
        TransitionImageLayout(
            *m_EditorViewportImage,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::eShaderReadOnlyOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eShaderRead,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eFragmentShader);
        m_EditorViewportLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        TransitionImageLayout(
            context.GetSwapChainImages()[m_ImageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eBottomOfPipe,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput);
    }

    void VulkanRendererAPI::SubmitEditorFrame(bool hasImGuiDrawData)
    {
        if (!m_EditorFrameActive)
            return;

        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        const vk::raii::Device& device = context.GetDevice();
        const vk::raii::Queue& queue = context.GetQueue();
        const vk::raii::SwapchainKHR& swapChain = context.GetSwapChain();
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        TransitionImageLayout(
            context.GetSwapChainImages()[m_ImageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe);
        commandBuffer.end();

        vk::PipelineStageFlags waitStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        vk::SubmitInfo submitInfo{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &*m_FrameManager->GetPresentCompleteSemaphore(m_FrameIndex),
            .pWaitDstStageMask = &waitStage,
            .commandBufferCount = 1,
            .pCommandBuffers = &*commandBuffer,
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &*m_FrameManager->GetRenderFinishedSemaphore(m_ImageIndex)
        };
        queue.submit(submitInfo, *m_FrameManager->GetInFlightFence(m_FrameIndex));

        vk::PresentInfoKHR presentInfo{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &*m_FrameManager->GetRenderFinishedSemaphore(m_ImageIndex),
            .swapchainCount = 1,
            .pSwapchains = &*swapChain,
            .pImageIndices = &m_ImageIndex
        };
        vk::Result result = queue.presentKHR(presentInfo);
        if (result == vk::Result::eSuboptimalKHR || result == vk::Result::eErrorOutOfDateKHR || m_FrameBufferResized)
        {
            m_FrameBufferResized = false;
            context.RecreateSwapChain();
        }
        m_FrameIndex = (m_FrameIndex + 1) % m_FrameManager->GetFramesInFlight();
        m_EditorFrameActive = false;
    }

    void VulkanRendererAPI::CreateEditorViewport()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        const vk::raii::Device& device = context.GetDevice();
        m_EditorViewportImageView = nullptr;
        m_EditorViewportSampler = nullptr;
        m_EditorViewportImage = nullptr;
        m_EditorViewportMemory = nullptr;

        m_EditorViewportExtent = context.GetSwapChainExtent();
        vk::ImageCreateInfo imageInfo{
            .imageType = vk::ImageType::e2D,
            .format = context.GetSwapChainSurfaceFormat().format,
            .extent = { m_EditorViewportExtent.width, m_EditorViewportExtent.height, 1 },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = vk::SampleCountFlagBits::e1,
            .tiling = vk::ImageTiling::eOptimal,
            .usage = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled,
            .sharingMode = vk::SharingMode::eExclusive,
            .initialLayout = vk::ImageLayout::eUndefined
        };
        m_EditorViewportImage = vk::raii::Image(device, imageInfo);

        vk::MemoryRequirements requirements = m_EditorViewportImage.getMemoryRequirements();
        vk::MemoryAllocateInfo allocateInfo{
            .allocationSize = requirements.size,
            .memoryTypeIndex = Utils::FindMemoryType(requirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
        };
        m_EditorViewportMemory = vk::raii::DeviceMemory(device, allocateInfo);
        m_EditorViewportImage.bindMemory(*m_EditorViewportMemory, 0);

        m_EditorViewportImageView = vk::raii::ImageView(device, vk::ImageViewCreateInfo{
            .image = *m_EditorViewportImage,
            .viewType = vk::ImageViewType::e2D,
            .format = imageInfo.format,
            .subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 }
        });
        m_EditorViewportSampler = vk::raii::Sampler(device, vk::SamplerCreateInfo{
            .magFilter = vk::Filter::eLinear,
            .minFilter = vk::Filter::eLinear,
            .mipmapMode = vk::SamplerMipmapMode::eLinear,
            .addressModeU = vk::SamplerAddressMode::eClampToEdge,
            .addressModeV = vk::SamplerAddressMode::eClampToEdge,
            .addressModeW = vk::SamplerAddressMode::eClampToEdge,
            .maxLod = 1.0f
        });
        m_EditorViewportLayout = vk::ImageLayout::eUndefined;
    }

    void VulkanRendererAPI::BeginEditorCommandBuffer(
        const VulkanGraphicsPipeline& graphicsPipeline,
        const VulkanDescriptor& descriptor)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});
        TransitionImageLayout(
            *m_EditorViewportImage,
            m_EditorViewportLayout,
            vk::ImageLayout::eColorAttachmentOptimal,
            m_EditorViewportLayout == vk::ImageLayout::eUndefined ? vk::AccessFlags2{} : vk::AccessFlagBits2::eShaderRead,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            m_EditorViewportLayout == vk::ImageLayout::eUndefined ? vk::PipelineStageFlags2{} : vk::PipelineStageFlagBits2::eFragmentShader,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput);
        m_EditorViewportLayout = vk::ImageLayout::eColorAttachmentOptimal;

        vk::RenderingAttachmentInfo attachment{
            .imageView = *m_EditorViewportImageView,
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f)
        };
        commandBuffer.beginRendering(vk::RenderingInfo{
            .renderArea = { { 0, 0 }, m_EditorViewportExtent },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachment
        });
        commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, graphicsPipeline.GetPipeline());
        commandBuffer.setViewport(0, vk::Viewport(0.0f, static_cast<float>(m_EditorViewportExtent.height), static_cast<float>(m_EditorViewportExtent.width), -static_cast<float>(m_EditorViewportExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), m_EditorViewportExtent));
        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, graphicsPipeline.GetLayout(), 0, *descriptor.Get(m_FrameIndex), nullptr);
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
        const VulkanDescriptor&                 descriptor,
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages,
        const vk::Extent2D&                     swapChainExtent,
        const std::vector<vk::raii::ImageView>& swapChainImageViews)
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

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, graphicsPipeline.GetLayout(), 0, *descriptor.Get(m_FrameIndex), nullptr);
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
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe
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
        TransitionImageLayout(
            swapChainImages[imageIndex],
            old_layout,
            new_layout,
            src_access_mask,
            dst_access_mask,
            src_stage_mask,
            dst_stage_mask);
    }

    void VulkanRendererAPI::TransitionImageLayout(
        vk::Image                      image,
        vk::ImageLayout                old_layout,
        vk::ImageLayout                new_layout,
        vk::AccessFlags2               src_access_mask,
        vk::AccessFlags2               dst_access_mask,
        vk::PipelineStageFlags2        src_stage_mask,
        vk::PipelineStageFlags2        dst_stage_mask)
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
        if (!m_RenderingActive)
            return;

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        const auto& vkVertexBuffer = static_cast<const VulkanVertexBuffer&>(vertexBuffer).GetBuffer();
        const auto& vkIndexBuffer  = static_cast<const VulkanIndexBuffer&> (indexBuffer) .GetBuffer();

        commandBuffer.bindVertexBuffers(0, { *vkVertexBuffer }, { 0 });
        commandBuffer.bindIndexBuffer(*vkIndexBuffer, 0, vk::IndexType::eUint32);

        commandBuffer.drawIndexed(indexBuffer.GetMaxCount(), 1, 0, 0, 0);
    }
}