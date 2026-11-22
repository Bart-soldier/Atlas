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

        CreateDescriptorSetLayout(device);
		CreateGraphicsPipeline   (device, swapChainSurfaceFormat);
        CreateCommandPool        (device, queueIndex            );
        CreateCommandBuffers     (device);
        CreateSyncObjects        (device, swapChainImages       );
        CreateDescriptorPool     (device);
	}

	void VulkanRendererAPI::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
	{
	}

    void VulkanRendererAPI::BeginRenderPass()
    {
        VulkanContext& context = static_cast<VulkanContext&>(Renderer::GetGraphicsContext());
        
        const vk::raii::Device&                 device              = context.GetDevice();
        const vk::raii::Queue&                  queue               = context.GetQueue();
        const vk::raii::SwapchainKHR&           swapChain           = context.GetSwapChain();
        const std::vector<vk::Image>&           swapChainImages     = context.GetSwapChainImages();
        const vk::Extent2D&                     swapChainExtent     = context.GetSwapChainExtent();
        const std::vector<vk::raii::ImageView>& swapChainImageViews = context.GetSwapChainImageViews();

        auto fenceResult = device.waitForFences(*m_InFlightFences[m_FrameIndex], vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to wait for fence!");
        }

        auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *m_PresentCompleteSemaphores[m_FrameIndex], nullptr);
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

        device.resetFences(*m_InFlightFences[m_FrameIndex]);

        m_CommandBuffers[m_FrameIndex].reset();

        StartRecordingCommandBuffer(m_ImageIndex, swapChainImages, swapChainExtent, swapChainImageViews);
    }

    void VulkanRendererAPI::EndRenderPass()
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
            .pWaitSemaphores      = &*m_PresentCompleteSemaphores[m_FrameIndex],
            .pWaitDstStageMask    = &waitDestinationStageMask,
            .commandBufferCount   = 1,
            .pCommandBuffers      = &*m_CommandBuffers[m_FrameIndex],
            .signalSemaphoreCount = 1,
            .pSignalSemaphores    = &*m_RenderFinishedSemaphores[m_ImageIndex]
        };

        queue.submit(submitInfo, *m_InFlightFences[m_FrameIndex]);

        const vk::PresentInfoKHR presentInfoKHR{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores    = &*m_RenderFinishedSemaphores[m_ImageIndex],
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

        m_FrameIndex = (m_FrameIndex + 1) % m_MaxFramesInFlight;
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

        vk::DescriptorSetLayoutCreateInfo layoutInfo {
            .bindingCount = 1,
            .pBindings    = &uboLayoutBinding
        };

        m_DescriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);
    }

    // TODO: Change with something generic when utils are added
    std::vector<char> readFile(const std::string& filename)
    {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);
        if (!file.is_open())
        {
            throw std::runtime_error("failed to open file!");
        }
        std::vector<char> buffer(file.tellg());
        file.seekg(0, std::ios::beg);
        file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        file.close();
        return buffer;
    }

	void VulkanRendererAPI::CreateGraphicsPipeline(const vk::raii::Device& device, const vk::SurfaceFormatKHR& swapChainSurfaceFormat)
    {
        vk::raii::ShaderModule shaderModule = CreateShaderModule(readFile("D:/VulkanEngine/Atlas/shaders/slang.spv"), device);

        vk::PipelineShaderStageCreateInfo vertShaderStageInfo {
            .stage  = vk::ShaderStageFlagBits::eVertex,
            .module = shaderModule,
            .pName  = "vertMain"
        };
        vk::PipelineShaderStageCreateInfo fragShaderStageInfo {
            .stage  = vk::ShaderStageFlagBits::eFragment,
            .module = shaderModule,
            .pName  = "fragMain" };
        vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

        // TODO: Generalize?
        auto bindingDescription    = Vertex::GetBindingDescription();
        auto attributeDescriptions = Vertex::GetAttributeDescriptions();
        vk::PipelineVertexInputStateCreateInfo vertexInputInfo {
            .vertexBindingDescriptionCount   = 1,
            .pVertexBindingDescriptions      = &bindingDescription,
            .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
            .pVertexAttributeDescriptions    = attributeDescriptions.data()
        };

        vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
            .topology = vk::PrimitiveTopology::eTriangleList
        };
        vk::PipelineViewportStateCreateInfo viewportState{
            .viewportCount = 1,
            .scissorCount  = 1
        };

        vk::PipelineRasterizationStateCreateInfo rasterizer{
            .depthClampEnable        = vk::False,
            .rasterizerDiscardEnable = vk::False,
            .polygonMode             = vk::PolygonMode::eFill,
            .cullMode                = vk::CullModeFlagBits::eBack,
            .frontFace               = vk::FrontFace::eCounterClockwise,
            .depthBiasEnable         = vk::False,
            .lineWidth               = 1.0f
        };

        vk::PipelineMultisampleStateCreateInfo multisampling{
            .rasterizationSamples = vk::SampleCountFlagBits::e1,
            .sampleShadingEnable  = vk::False
        };

        vk::PipelineColorBlendAttachmentState colorBlendAttachment{
            .blendEnable    = vk::False,
            .colorWriteMask = vk::ColorComponentFlagBits::eR |
                              vk::ColorComponentFlagBits::eG |
                              vk::ColorComponentFlagBits::eB |
                              vk::ColorComponentFlagBits::eA
        };

        vk::PipelineColorBlendStateCreateInfo colorBlending{
            .logicOpEnable   = vk::False,
            .logicOp         = vk::LogicOp::eCopy,
            .attachmentCount = 1,
            .pAttachments    = &colorBlendAttachment
        };

        std::vector<vk::DynamicState> dynamicStates = {
            vk::DynamicState::eViewport,
            vk::DynamicState::eScissor
        };
        vk::PipelineDynamicStateCreateInfo dynamicState{
            .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
            .pDynamicStates    = dynamicStates.data()
        };

        vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
            .setLayoutCount         = 1,
            .pSetLayouts            = &*m_DescriptorSetLayout,
            .pushConstantRangeCount = 0
        };
        m_PipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

        vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
            {.stageCount              = 2,
             .pStages                 = shaderStages,
             .pVertexInputState       = &vertexInputInfo,
             .pInputAssemblyState     = &inputAssembly,
             .pViewportState          = &viewportState,
             .pRasterizationState     = &rasterizer,
             .pMultisampleState       = &multisampling,
             .pColorBlendState        = &colorBlending,
             .pDynamicState           = &dynamicState,
             .layout                  = m_PipelineLayout,
             .renderPass              = nullptr
            },
            {.colorAttachmentCount    = 1,
             .pColorAttachmentFormats = &swapChainSurfaceFormat.format
        }
        };

        m_GraphicsPipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
    }

    void VulkanRendererAPI::CreateCommandPool(const vk::raii::Device& device, const uint32_t& queueIndex)
    {
        vk::CommandPoolCreateInfo poolInfo{
            .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = queueIndex
        };
        m_CommandPool = vk::raii::CommandPool(device, poolInfo);
    }

    void VulkanRendererAPI::CreateCommandBuffers(const vk::raii::Device& device)
    {
        vk::CommandBufferAllocateInfo allocInfo{
            .commandPool        = m_CommandPool,
            .level              = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = static_cast<uint32_t>(m_MaxFramesInFlight)
        };

        m_CommandBuffers = vk::raii::CommandBuffers(device, allocInfo);
    }

    void VulkanRendererAPI::CreateSyncObjects(
        const vk::raii::Device&       device,
        const std::vector<vk::Image>& swapChainImages)
    {
        assert(m_PresentCompleteSemaphores.empty() &&
               m_RenderFinishedSemaphores .empty() &&
               m_InFlightFences           .empty()   );

        m_RenderFinishedSemaphores.reserve(swapChainImages.size());

        for (size_t i = 0; i < swapChainImages.size(); ++i)
        {
            m_RenderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
        }

        m_PresentCompleteSemaphores.reserve(m_MaxFramesInFlight);
        m_InFlightFences           .reserve(m_MaxFramesInFlight);

        for (size_t i = 0; i < m_MaxFramesInFlight; ++i)
        {
            m_PresentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
            m_InFlightFences           .emplace_back(device, vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
        }
    }

    void VulkanRendererAPI::CreateDescriptorPool(const vk::raii::Device& device)
    {
        vk::DescriptorPoolSize poolSize {
            .type            = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = m_MaxFramesInFlight
        };

        vk::DescriptorPoolCreateInfo poolInfo {
            .flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets       = m_MaxFramesInFlight,
            .poolSizeCount = 1,
            .pPoolSizes    = &poolSize
        };

        m_DescriptorPool = vk::raii::DescriptorPool(device, poolInfo);
    }

    void VulkanRendererAPI::StartRecordingCommandBuffer(
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages,
        const vk::Extent2D&                     swapChainExtent,
        const std::vector<vk::raii::ImageView>& swapChainImageViews)
    {
        auto& commandBuffer = m_CommandBuffers[m_FrameIndex];
        commandBuffer.begin({});

        // Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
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
                .offset = {0, 0},
                .extent = swapChainExtent
            },
            .layerCount           = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments    = &attachmentInfo
        };

        commandBuffer.beginRendering(renderingInfo);
        commandBuffer.bindPipeline  (vk::PipelineBindPoint::eGraphics, *m_GraphicsPipeline);
        commandBuffer.setViewport   (0, vk::Viewport(0.0f, static_cast<float>(swapChainExtent.height), static_cast<float>(swapChainExtent.width), -static_cast<float>(swapChainExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor    (0, vk::Rect2D(vk::Offset2D(0, 0), swapChainExtent));
    }

    void VulkanRendererAPI::StopRecordingCommandBuffer(
              uint32_t                          imageIndex,
        const std::vector<vk::Image>&           swapChainImages)
    {
        auto& commandBuffer = m_CommandBuffers[m_FrameIndex];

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

	vk::raii::ShaderModule VulkanRendererAPI::CreateShaderModule(const std::vector<char>& code, const vk::raii::Device& device) const
	{
		vk::ShaderModuleCreateInfo createInfo{ .codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t*>(code.data()) };
		vk::raii::ShaderModule     shaderModule{ device, createInfo };

		return shaderModule;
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

        m_CommandBuffers[m_FrameIndex].pipelineBarrier2(dependency_info);
    }

    void VulkanRendererAPI::Draw(
        const std::shared_ptr<VertexBuffer> & vertexBuffer,
        const std::shared_ptr<IndexBuffer>  & indexBuffer,
        const std::shared_ptr<UniformBuffer>& uniformBuffer)
    {
        auto& commandBuffer = m_CommandBuffers[m_FrameIndex];

        VkBuffer vkVertexBuffer = reinterpret_cast<VkBuffer>(vertexBuffer->GetRendererID());
        VkBuffer vkIndexBuffer  = reinterpret_cast<VkBuffer>(indexBuffer ->GetRendererID());

        commandBuffer.bindVertexBuffers(0, { vkVertexBuffer }, { 0 });
        commandBuffer.bindIndexBuffer(vkIndexBuffer, 0, vk::IndexType::eUint32);

        const vk::raii::DescriptorSet& descriptorSet = static_cast<const VulkanUniformBuffer&>(*uniformBuffer).GetDescriptorSet(m_FrameIndex);

        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, m_PipelineLayout, 0, *descriptorSet, nullptr);

        commandBuffer.drawIndexed(indexBuffer->GetMaxCount(), 1, 0, 0, 0);
    }
}