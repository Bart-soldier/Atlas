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

        m_FramebufferExtent = vk::Extent2D{ swapChainExtent.width, swapChainExtent.height };
        m_FramebufferResized = true;
    }

    void VulkanRendererAPI::CreateFramebuffers()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
        const vk::raii::Device&         device                 = context.GetDevice();
        const vk::raii::PhysicalDevice& physicalDevice         = context.GetPhysicalDevice();
        const vk::SurfaceFormatKHR&     swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const vk::Format&               depthFormat            = context.GetDepthFormat();

        uint32_t framesInFlight = m_FrameManager->GetFramesInFlight();

        // Color
        m_FramebufferColorImages    .clear();
        m_FramebufferColorMemories  .clear();
        m_FramebufferColorImageViews.clear();

        m_FramebufferColorImages    .reserve(framesInFlight);
        m_FramebufferColorMemories  .reserve(framesInFlight);
        m_FramebufferColorImageViews.reserve(framesInFlight);

        // Entity
        m_FramebufferEntityImages    .clear();
        m_FramebufferEntityMemories  .clear();
        m_FramebufferEntityImageViews.clear();

        m_FramebufferEntityImages    .reserve(framesInFlight);
        m_FramebufferEntityMemories  .reserve(framesInFlight);
        m_FramebufferEntityImageViews.reserve(framesInFlight);

        // Depth
        m_FramebufferDepthImages    .clear();
        m_FramebufferDepthMemories  .clear();
        m_FramebufferDepthImageViews.clear();

        m_FramebufferDepthImages    .reserve(framesInFlight);
        m_FramebufferDepthMemories  .reserve(framesInFlight);
        m_FramebufferDepthImageViews.reserve(framesInFlight);

        for (uint32_t i = 0; i < framesInFlight; ++i)
        {
            // Color
            vk::ImageCreateInfo colorImageInfo{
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

            m_FramebufferColorImages.emplace_back(device, colorImageInfo);

            vk::MemoryRequirements colorMemReqs = m_FramebufferColorImages[i].getMemoryRequirements();
            vk::MemoryAllocateInfo colorAllocInfo{
                .allocationSize  = colorMemReqs.size,
                .memoryTypeIndex = VulkanUtils::FindMemoryType(physicalDevice, colorMemReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
            };

            m_FramebufferColorMemories.emplace_back(device, colorAllocInfo);
            m_FramebufferColorImages[i].bindMemory(*m_FramebufferColorMemories[i], 0);

            vk::ImageViewCreateInfo colorViewInfo{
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

            m_FramebufferColorImageViews.emplace_back(device, colorViewInfo);

            // Entity
            vk::ImageCreateInfo entityImageInfo{
                .imageType     = vk::ImageType::e2D,
                .format        = vk::Format::eR32Sint,
                .extent        = { m_FramebufferExtent.width, m_FramebufferExtent.height, 1 },
                .mipLevels     = 1,
                .arrayLayers   = 1,
                .samples       = vk::SampleCountFlagBits::e1,
                .tiling        = vk::ImageTiling::eOptimal,
                .usage         = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc,
                .sharingMode   = vk::SharingMode::eExclusive,
                .initialLayout = vk::ImageLayout::eUndefined
            };

            m_FramebufferEntityImages.emplace_back(device, entityImageInfo);

            vk::MemoryRequirements entityMemReqs = m_FramebufferEntityImages[i].getMemoryRequirements();
            vk::MemoryAllocateInfo entityAllocInfo{
                .allocationSize  = entityMemReqs.size,
                .memoryTypeIndex = VulkanUtils::FindMemoryType(physicalDevice, entityMemReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
            };

            m_FramebufferEntityMemories.emplace_back(device, entityAllocInfo);
            m_FramebufferEntityImages[i].bindMemory(*m_FramebufferEntityMemories[i], 0);

            vk::ImageViewCreateInfo entityViewInfo{
                .image            = *m_FramebufferEntityImages[i],
                .viewType         = vk::ImageViewType::e2D,
                .format           = vk::Format::eR32Sint,
                .subresourceRange = {
                    .aspectMask     = vk::ImageAspectFlagBits::eColor,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            m_FramebufferEntityImageViews.emplace_back(device, entityViewInfo);

            // Depth
            vk::ImageCreateInfo depthImageInfo{
                .imageType     = vk::ImageType::e2D,
                .format        = depthFormat,
                .extent        = { m_FramebufferExtent.width, m_FramebufferExtent.height, 1 },
                .mipLevels     = 1,
                .arrayLayers   = 1,
                .samples       = vk::SampleCountFlagBits::e1,
                .tiling        = vk::ImageTiling::eOptimal,
                .usage         = vk::ImageUsageFlagBits::eDepthStencilAttachment,
                .sharingMode   = vk::SharingMode::eExclusive,
                .initialLayout = vk::ImageLayout::eUndefined
            };

            m_FramebufferDepthImages.emplace_back(device, depthImageInfo);

            vk::MemoryRequirements depthMemReqs = m_FramebufferDepthImages[i].getMemoryRequirements();
            vk::MemoryAllocateInfo depthAllocInfo{
                .allocationSize  = depthMemReqs.size,
                .memoryTypeIndex = VulkanUtils::FindMemoryType(physicalDevice, depthMemReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
            };

            m_FramebufferDepthMemories.emplace_back(device, depthAllocInfo);
            m_FramebufferDepthImages[i].bindMemory(*m_FramebufferDepthMemories[i], 0);

            vk::ImageViewCreateInfo depthViewInfo{
                .image            = *m_FramebufferDepthImages[i],
                .viewType         = vk::ImageViewType::e2D,
                .format           = depthFormat,
                .subresourceRange = {
                    .aspectMask     = vk::ImageAspectFlagBits::eDepth,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            m_FramebufferDepthImageViews.emplace_back(device, depthViewInfo);
        }

        m_EntityReadbacks.resize(framesInFlight);
        CreateEntityStagingBuffers();
    }

    void VulkanRendererAPI::CreateEntityStagingBuffers()
    {
        const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
	    const vk::raii::Device&         device         = context.GetDevice();
	    const vk::raii::PhysicalDevice& physicalDevice = context.GetPhysicalDevice();

	    uint32_t framesInFlight = m_FrameManager->GetFramesInFlight();

	    m_EntityStagingBuffers .clear();
	    m_EntityStagingMemories.clear();
	    m_EntityStagingBuffers .reserve(framesInFlight);
	    m_EntityStagingMemories.reserve(framesInFlight);

	    for (uint32_t i = 0; i < framesInFlight; ++i)
	    {
		    vk::BufferCreateInfo bufferInfo{
			    .size        = sizeof(int32_t),
			    .usage       = vk::BufferUsageFlagBits::eTransferDst,
			    .sharingMode = vk::SharingMode::eExclusive
		    };
		    m_EntityStagingBuffers.emplace_back(device, bufferInfo);

		    vk::MemoryRequirements memReqs = m_EntityStagingBuffers[i].getMemoryRequirements();
		    vk::MemoryAllocateInfo allocInfo{
			    .allocationSize  = memReqs.size,
			    .memoryTypeIndex = VulkanUtils::FindMemoryType(
				    physicalDevice,
				    memReqs.memoryTypeBits,
				    vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			    )
		    };
		    m_EntityStagingMemories.emplace_back(device, allocInfo);
		    m_EntityStagingBuffers[i].bindMemory(*m_EntityStagingMemories[i], 0);
	    }
    }

    void VulkanRendererAPI::RecreateFramebuffers()
    {
        WaitIdle();
        CreateFramebuffers();
    }

    void* VulkanRendererAPI::GetFramebuffer() const
    {
        return m_Framebuffer;
    }

    void VulkanRendererAPI::SetFramebuffer(void* framebuffer)
    {
        m_Framebuffer = framebuffer;
    }

    void VulkanRendererAPI::RequestEntityReadback(int32_t x, int32_t y, std::function<void(int32_t)> onComplete)
    {
        auto& readback = m_EntityReadbacks[m_FrameIndex];
        readback.x          = x;
        readback.y          = y;
        readback.onComplete = std::move(onComplete);
        readback.requested  = true;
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

    void VulkanRendererAPI::BeginGraphicsRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor)
    {
        BeginFrame();

        const auto& vkGraphicsPipeline = static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline);
        const auto& vkDescriptor       = static_cast<const VulkanDescriptor&>      (descriptor);

        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.begin({});

        // Color
        TransitionImageLayout(
            *m_FramebufferColorImages[m_FrameIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

        vk::RenderingAttachmentInfo colorAttachmentInfo = {
            .imageView   = *m_FramebufferColorImageViews[m_FrameIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eStore,
            .clearValue  = clearColor
        };

        // Entity
        TransitionImageLayout(
            *m_FramebufferEntityImages[m_FrameIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eTopOfPipe,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        vk::ClearValue clearEntity = vk::ClearColorValue(-1.0f, 0.0f, 0.0f, 0.0f);

        vk::RenderingAttachmentInfo entityAttachmentInfo = {
            .imageView   = *m_FramebufferEntityImageViews[m_FrameIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eStore,
            .clearValue  = clearEntity
        };

        // Depth
        TransitionImageLayout(
            *m_FramebufferDepthImages[m_FrameIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth
        );

        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

        vk::RenderingAttachmentInfo depthAttachmentInfo = {
            .imageView   = *m_FramebufferDepthImageViews[m_FrameIndex],
            .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eDontCare,
            .clearValue  = clearDepth
        };

        // Rendering info
        const std::array<vk::RenderingAttachmentInfo, 2> colorAttachments = {
            colorAttachmentInfo,
            entityAttachmentInfo
        };

        vk::RenderingInfo renderingInfo = {
            .renderArea = {
                .offset = { 0, 0 },
                .extent = m_FramebufferExtent
        },
            .layerCount           = 1,
            .colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size()),
            .pColorAttachments    = colorAttachments.data(),
            .pDepthAttachment     = &depthAttachmentInfo
        };

        commandBuffer.beginRendering(renderingInfo);
        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetPipeline());
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(m_FramebufferExtent.height), static_cast<float>(m_FramebufferExtent.width), -static_cast<float>(m_FramebufferExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), m_FramebufferExtent));

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, vkGraphicsPipeline.GetLayout(), 0, *vkDescriptor.Get(m_FrameIndex), nullptr);
    }

    void VulkanRendererAPI::EndGraphicsRenderingPass()
    {
        auto& commandBuffer = m_FrameManager->GetCommandBuffer(m_FrameIndex);
        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionImageLayout(
            *m_FramebufferColorImages[m_FrameIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::eShaderReadOnlyOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eShaderRead,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eFragmentShader,
            vk::ImageAspectFlagBits::eColor
        );

        TransitionImageLayout(
            *m_FramebufferEntityImages[m_FrameIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::eTransferSrcOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eTransferRead,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eTransfer,
            vk::ImageAspectFlagBits::eColor
        );

        auto& readback = m_EntityReadbacks[m_FrameIndex];
        if (readback.requested && m_FramebufferExtent.width > 0 && m_FramebufferExtent.height > 0)
        {
            vk::BufferImageCopy copyRegion{
                .bufferOffset      = 0,
                .bufferRowLength   = 0,
                .bufferImageHeight = 0,
                .imageSubresource  = {
                    .aspectMask     = vk::ImageAspectFlagBits::eColor,
                    .mipLevel       = 0,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                },
                .imageOffset = { readback.x, static_cast<int32_t>(m_FramebufferExtent.height - readback.y - 1), 0 },
                .imageExtent = { 1, 1, 1 }
            };

            commandBuffer.copyImageToBuffer(
                *m_FramebufferEntityImages[m_FrameIndex],
                vk::ImageLayout::eTransferSrcOptimal,
                *m_EntityStagingBuffers[m_FrameIndex],
                copyRegion
            );

            readback.requested = false;
            readback.completed = true;
        }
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

        if (m_FramebufferResized)
        {
            RecreateFramebuffers();
            m_FramebufferResized = false;
        }

        auto fenceResult = device.waitForFences(*m_FrameManager->GetInFlightFence(m_FrameIndex), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            ATLAS_CORE_CRITICAL("Failed to wait for fence!");
        }

        auto& readback = m_EntityReadbacks[m_FrameIndex];
        if (readback.completed)
        {
            int32_t entityID;

            void* mapped = m_EntityStagingMemories[m_FrameIndex].mapMemory(0, sizeof(int32_t));
            std::memcpy(&entityID, mapped, sizeof(int32_t));
            m_EntityStagingMemories[m_FrameIndex].unmapMemory();

            readback.completed = false;

            if (readback.onComplete)
            {
                auto callback = std::move(readback.onComplete);
                readback.onComplete = nullptr;
                callback(entityID);
            }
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