#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Atlas
{
	VulkanRendererAPI::VulkanRendererAPI() :
        m_MaxFramesInFlight(2)
	{
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&       device                 = context.GetDevice();
        const uint32_t&               queueIndex             = context.GetQueueIndex();
        const vk::SurfaceFormatKHR&   swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const std::vector<vk::Image>& swapChainImages        = context.GetSwapChainImages();

        m_DescriptorAllocator = std::make_unique<VulkanDescriptorAllocator>(device);
        CreateDescriptorSetLayout(device);
        m_GraphicsPipeline = std::make_unique<VulkanPipeline>(
            device,
            swapChainSurfaceFormat,
            m_DescriptorSetLayout->GetLayout(),
            std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv");
        m_FrameManager = std::make_unique<VulkanFrameManager>(device, queueIndex, m_MaxFramesInFlight, swapChainImages);
        m_ImagesInFlight.resize(swapChainImages.size(), nullptr);
        CreateViewportResources();
	}

    void VulkanRendererAPI::EndSceneRenderPass()
    {
        if (!m_FrameActive)
            return;

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();
        TransitionViewportImage(
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::eShaderReadOnlyOptimal);
    }

    void VulkanRendererAPI::BeginImGuiRenderPass()
    {
        if (!m_FrameActive)
            return;

        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        const auto& swapChainImages = context.GetSwapChainImages();
        const auto& swapChainImageViews = context.GetSwapChainImageViews();
        const auto& extent = context.GetSwapChainExtent();

        TransitionImageLayout(
            swapChainImages,
            m_ImageIndex,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eTopOfPipe,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView = swapChainImageViews[m_ImageIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f)
        };
        vk::RenderingInfo renderingInfo = {
            .renderArea = { .offset = { 0, 0 }, .extent = extent },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachmentInfo
        };
        m_FrameManager->GetCommandBuffer(m_FrameIndex).beginRendering(renderingInfo);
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

    void VulkanRendererAPI::BeginRenderPass()
    {
        m_FrameActive = false;
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to wait for fence!");
        }

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_FrameManager->GetImageAvailableSemaphore(m_FrameIndex), nullptr);
        m_ImageIndex = imageIndex;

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

        if (m_ImagesInFlight[m_ImageIndex] != nullptr)
        {
            device.waitForFences(
                vk::ArrayProxy<const vk::Fence>(1, &m_ImagesInFlight[m_ImageIndex]),
                vk::True,
                UINT64_MAX);
        }
        m_ImagesInFlight[m_ImageIndex] = *m_FrameManager->GetInFlightFence(m_FrameIndex);

        device.resetFences(*m_FrameManager->GetInFlightFence(m_FrameIndex));

        m_FrameManager->GetCommandBuffer(m_FrameIndex).reset();

        StartRecordingCommandBuffer(m_ImageIndex, swapChainImages, swapChainExtent, swapChainImageViews);
        m_FrameActive = true;
    }

    void VulkanRendererAPI::EndRenderPass()
    {
        if (!m_FrameActive)
        {
            return;
        }

        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();

        m_FrameManager->GetCommandBuffer(m_FrameIndex).endRendering();
        StopRecordingCommandBuffer(m_ImageIndex, swapChainImages);

        vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);

        const vk::SubmitInfo submitInfo{
            .waitSemaphoreCount   = 1,
            .pWaitSemaphores      = &*m_FrameManager->GetImageAvailableSemaphore(m_FrameIndex),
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
            RecreateSwapchainResources();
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

        m_FrameIndex = (m_FrameIndex + 1) % m_MaxFramesInFlight;
        m_FrameActive = false;
    }

    void VulkanRendererAPI::RecreateSwapchainResources()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        m_FrameManager->RecreateRenderFinishedSemaphores(context.GetSwapChainImages());
        m_ImagesInFlight.assign(context.GetSwapChainImages().size(), nullptr);
        DestroyViewportResources();
        CreateViewportResources();
        m_GraphicsPipeline = std::make_unique<VulkanPipeline>(
            context.GetDevice(),
            context.GetSwapChainSurfaceFormat(),
            m_DescriptorSetLayout->GetLayout(),
            std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv");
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

    void VulkanRendererAPI::CreateDescriptorSetLayout(const vk::raii::Device& device)
    {
        vk::DescriptorSetLayoutBinding uboLayoutBinding {
            .binding         = 0,
            .descriptorType  = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = 1,
            .stageFlags      = vk::ShaderStageFlagBits::eVertex
        };

        m_DescriptorSetLayout = std::make_unique<VulkanDescriptorSetLayout>(
            device,
            std::vector<vk::DescriptorSetLayoutBinding>{ uboLayoutBinding });
    }

    void VulkanRendererAPI::StartRecordingCommandBuffer(
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages,
        const vk::Extent2D&                     swapChainExtent,
        const std::vector<vk::raii::ImageView>& swapChainImageViews)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});

        // Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
        TransitionViewportImage(
            m_ViewportImageLayout,
            vk::ImageLayout::eColorAttachmentOptimal);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView = m_ViewportImageView,
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f)
        };
        vk::RenderingInfo renderingInfo = {
            .renderArea = { .offset = { 0, 0 }, .extent = swapChainExtent },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachmentInfo
        };
        commandBuffer.beginRendering(renderingInfo);
        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, *m_GraphicsPipeline->GetPipeline());
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(swapChainExtent.height), static_cast<float>(swapChainExtent.width), -static_cast<float>(swapChainExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), swapChainExtent));
    }

    void VulkanRendererAPI::CreateViewportResources()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        const auto& device = context.GetDevice();
        const auto extent = context.GetSwapChainExtent();
        const auto format = context.GetSwapChainSurfaceFormat().format;

        vk::ImageCreateInfo imageInfo = {
            .imageType = vk::ImageType::e2D,
            .format = format,
            .extent = { extent.width, extent.height, 1 },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = vk::SampleCountFlagBits::e1,
            .tiling = vk::ImageTiling::eOptimal,
            .usage = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled,
            .sharingMode = vk::SharingMode::eExclusive,
            .initialLayout = vk::ImageLayout::eUndefined
        };
        m_ViewportImage = vk::raii::Image(device, imageInfo);
        auto requirements = m_ViewportImage.getMemoryRequirements();
        auto properties = context.GetPhysicalDevice().getMemoryProperties();
        uint32_t memoryType = ~0u;
        for (uint32_t i = 0; i < properties.memoryTypeCount; ++i)
        {
            if ((requirements.memoryTypeBits & (1u << i)) &&
                (properties.memoryTypes[i].propertyFlags & vk::MemoryPropertyFlagBits::eDeviceLocal))
            {
                memoryType = i;
                break;
            }
        }
        if (memoryType == ~0u)
            throw std::runtime_error("Failed to find viewport image memory type");
        m_ViewportImageMemory = vk::raii::DeviceMemory(device, vk::MemoryAllocateInfo{
            .allocationSize = requirements.size,
            .memoryTypeIndex = memoryType
        });
        m_ViewportImage.bindMemory(*m_ViewportImageMemory, 0);

        m_ViewportImageView = vk::raii::ImageView(device, vk::ImageViewCreateInfo{
            .image = *m_ViewportImage,
            .viewType = vk::ImageViewType::e2D,
            .format = format,
            .subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 }
        });
        m_ViewportSampler = vk::raii::Sampler(device, vk::SamplerCreateInfo{
            .magFilter = vk::Filter::eLinear,
            .minFilter = vk::Filter::eLinear,
            .mipmapMode = vk::SamplerMipmapMode::eLinear,
            .addressModeU = vk::SamplerAddressMode::eClampToEdge,
            .addressModeV = vk::SamplerAddressMode::eClampToEdge,
            .addressModeW = vk::SamplerAddressMode::eClampToEdge,
            .maxLod = 1.0f
        });
        m_ViewportImageLayout = vk::ImageLayout::eUndefined;
        m_ViewportImageViewHandle = reinterpret_cast<void*>(static_cast<VkImageView>(*m_ViewportImageView));
    }

    void VulkanRendererAPI::DestroyViewportResources()
    {
        m_ViewportTexture = nullptr;
        m_ViewportSampler = nullptr;
        m_ViewportImageView = nullptr;
        m_ViewportImageMemory = nullptr;
        m_ViewportImage = nullptr;
        m_ViewportImageViewHandle = nullptr;
    }

    void VulkanRendererAPI::TransitionViewportImage(vk::ImageLayout oldLayout, vk::ImageLayout newLayout)
    {
        TransitionImageLayout(
            *m_ViewportImage,
            oldLayout,
            newLayout,
            oldLayout == vk::ImageLayout::eUndefined ? vk::AccessFlags2{} : vk::AccessFlagBits2::eColorAttachmentWrite,
            newLayout == vk::ImageLayout::eShaderReadOnlyOptimal ? vk::AccessFlagBits2::eShaderSampledRead : vk::AccessFlagBits2::eColorAttachmentWrite,
            oldLayout == vk::ImageLayout::eUndefined ? vk::PipelineStageFlagBits2::eTopOfPipe : vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            newLayout == vk::ImageLayout::eShaderReadOnlyOptimal ? vk::PipelineStageFlagBits2::eFragmentShader : vk::PipelineStageFlagBits2::eColorAttachmentOutput);
        m_ViewportImageLayout = newLayout;
    }

    void VulkanRendererAPI::StopRecordingCommandBuffer(
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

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

    void VulkanRendererAPI::TransitionImageLayout(
        vk::Image               image,
        vk::ImageLayout         oldLayout,
        vk::ImageLayout         newLayout,
        vk::AccessFlags2        srcAccess,
        vk::AccessFlags2        dstAccess,
        vk::PipelineStageFlags2 srcStage,
        vk::PipelineStageFlags2 dstStage)
    {
        vk::ImageMemoryBarrier2 barrier = {
            .srcStageMask = srcStage,
            .srcAccessMask = srcAccess,
            .dstStageMask = dstStage,
            .dstAccessMask = dstAccess,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = image,
            .subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 }
        };
        m_FrameManager->GetCommandBuffer(m_FrameIndex).pipelineBarrier2(vk::DependencyInfo{
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &barrier
        });
    }

    void VulkanRendererAPI::Draw(
        const std::shared_ptr<VertexBuffer> & vertexBuffer,
        const std::shared_ptr<IndexBuffer>  & indexBuffer,
        const std::shared_ptr<UniformBuffer>& uniformBuffer)
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);

        const auto& vkVertexBuffer = static_cast<const VulkanVertexBuffer&>(*vertexBuffer).GetBuffer();
        const auto& vkIndexBuffer  = static_cast<const VulkanIndexBuffer&>(*indexBuffer).GetBuffer();

        commandBuffer.bindVertexBuffers(0, { *vkVertexBuffer }, { 0 });
        commandBuffer.bindIndexBuffer(*vkIndexBuffer, 0, vk::IndexType::eUint32);

        const vk::raii::DescriptorSet& descriptorSet = static_cast<const VulkanUniformBuffer&>(*uniformBuffer).GetDescriptorSet(m_FrameIndex);

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, m_GraphicsPipeline->GetLayout(), 0, *descriptorSet, nullptr);

        commandBuffer.drawIndexed(indexBuffer->GetMaxCount(), 1, 0, 0, 0);
    }
}