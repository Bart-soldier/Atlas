#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanFramebuffer.h"

#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/src/Platform/Vulkan/VulkanUtils.h"

#include <backends/imgui_impl_vulkan.h>

namespace Atlas
{
	static const uint32_t s_MaxFrameBufferSize = 8192;

	namespace Utils
	{
		inline bool IsDepthFormat(FramebufferTextureFormat format)
		{
			switch (format)
			{
			case FramebufferTextureFormat::DEPTH24_STENCIL8:  return true;
			case FramebufferTextureFormat::DEPTH32F_STENCIL8: return true;
			case FramebufferTextureFormat::DEPTH32F:          return true;
			}

			return false;
		}

        inline vk::Format AtlasFBTextureFormatToVkFormat(FramebufferTextureFormat format)
		{
			switch (format)
			{
            case FramebufferTextureFormat::RGBA8:             return vk::Format::eB8G8R8A8Srgb;
            case FramebufferTextureFormat::RGBA16:            return vk::Format::eR16G16B16A16Unorm;
			case FramebufferTextureFormat::RGBA16F:           return vk::Format::eR16G16B16A16Sfloat;
			case FramebufferTextureFormat::RED32I:            return vk::Format::eR32Sint;
			case FramebufferTextureFormat::RED32F:            return vk::Format::eR32Sfloat;

            case FramebufferTextureFormat::DEPTH24_STENCIL8:  return vk::Format::eD24UnormS8Uint;
            case FramebufferTextureFormat::DEPTH32F_STENCIL8: return vk::Format::eD32SfloatS8Uint;
            case FramebufferTextureFormat::DEPTH32F:          return vk::Format::eD32Sfloat;
			}

			ATLAS_CORE_ASSERT(false, "Format not supported for color framebuffers!");
			return vk::Format::eUndefined;
		}

        inline uint32_t AtlasFBTextureFormatToBytes(FramebufferTextureFormat format)
		{
			switch (format)
			{
            case FramebufferTextureFormat::RGBA8:             return 4;
            case FramebufferTextureFormat::RGBA16:            return 8;
            case FramebufferTextureFormat::RGBA16F:           return 8;

            case FramebufferTextureFormat::RED32I:            return 4;
            case FramebufferTextureFormat::RED32F:            return 4;

            case FramebufferTextureFormat::DEPTH24_STENCIL8:  return 4;
            case FramebufferTextureFormat::DEPTH32F_STENCIL8: return 8;
            case FramebufferTextureFormat::DEPTH32F:          return 4;
			}

			ATLAS_CORE_ERROR("Unsupported framebuffer texture format.");
			return 0;
		}

        inline vk::ImageUsageFlags AtlasFBUsageToVkImageUsageFlags(FramebufferUsageBits usage)
        {
            constexpr std::array<std::pair<FramebufferUsageBits, vk::ImageUsageFlagBits>, 3> mappings{{
                {FramebufferUsageBits::TRANSFER_SRC, vk::ImageUsageFlagBits::eTransferSrc},
                {FramebufferUsageBits::TRANSFER_DST, vk::ImageUsageFlagBits::eTransferDst},
                {FramebufferUsageBits::SAMPLED,      vk::ImageUsageFlagBits::eSampled},
            }};

            vk::ImageUsageFlags flags{};
            for (const auto& [src, dst] : mappings)
            {
                if ((usage & src) == src)
                {
                    flags |= dst;
                }
            }
            return flags;
        }

        inline vk::ImageLayout AtlasFBUsageToVkImageLayout(FramebufferUsageBits usage)
        {
            if ((usage & FramebufferUsageBits::TRANSFER_SRC) == FramebufferUsageBits::TRANSFER_SRC) return vk::ImageLayout::eTransferSrcOptimal;
            if ((usage & FramebufferUsageBits::SAMPLED)      == FramebufferUsageBits::SAMPLED)      return vk::ImageLayout::eShaderReadOnlyOptimal;

            ATLAS_CORE_ERROR("Unsupported framebuffer usage.");
            return vk::ImageLayout::eUndefined;
        }

        inline vk::AccessFlagBits2 AtlasFBUsageToVkAccessFlagBits2(FramebufferUsageBits usage)
        {
            if ((usage & FramebufferUsageBits::TRANSFER_SRC) == FramebufferUsageBits::TRANSFER_SRC) return vk::AccessFlagBits2::eTransferRead;
            if ((usage & FramebufferUsageBits::SAMPLED)      == FramebufferUsageBits::SAMPLED)      return vk::AccessFlagBits2::eShaderRead;

            ATLAS_CORE_ERROR("Unsupported framebuffer usage.");
            return (vk::AccessFlagBits2)0;
        }

        inline vk::PipelineStageFlagBits2 AtlasFBUsageToVkPipelineStageFlagBits2(FramebufferUsageBits usage)
        {
            if ((usage & FramebufferUsageBits::TRANSFER_SRC) == FramebufferUsageBits::TRANSFER_SRC) return vk::PipelineStageFlagBits2::eTransfer;
            if ((usage & FramebufferUsageBits::SAMPLED)      == FramebufferUsageBits::SAMPLED)      return vk::PipelineStageFlagBits2::eFragmentShader;

            ATLAS_CORE_ERROR("Unsupported framebuffer usage.");
            return (vk::PipelineStageFlagBits2)0;
        }
	}

	VulkanFramebuffer::VulkanFramebuffer(const FramebufferSpecification& spec)
		: m_Specification(spec)
	{
		for (auto spec : m_Specification.Attachments.Attachments)
		{
			if (!Utils::IsDepthFormat(spec.TextureFormat))
			{
				m_ColorAttachmentSpecifications.emplace_back(spec);
			}
			else
			{
				m_DepthAttachmentSpecification = spec;
			}
		}

		Init(m_Specification.Width, m_Specification.Height);
	}

	VulkanFramebuffer::~VulkanFramebuffer()
	{
		Reset();
	}

    void VulkanFramebuffer::Init(uint32_t width, uint32_t height)
    {
        Renderer::WaitIdle();

        if (width == 0 || height == 0 || width > s_MaxFrameBufferSize || height > s_MaxFrameBufferSize)
        {
            ATLAS_CORE_WARN("Attempted to resize frame buffer to {0}, {1}", width, height);
            return;
        }

        m_Specification.Width  = width;
        m_Specification.Height = height;

        Invalidate();
    }

	void VulkanFramebuffer::Reset()
	{
		m_FramebufferColorImages    .clear();
		m_FramebufferColorMemories  .clear();
		m_FramebufferColorImageViews.clear();

		m_FramebufferDepthImage    .clear();
		m_FramebufferDepthMemory   .clear();
		m_FramebufferDepthImageView.clear();

        m_FramebufferStagingBuffers .clear();
        m_FramebufferStagingMemories.clear();

        m_PixelReadRequests.clear();

        RemoveImGuiTextures();
	}

    void VulkanFramebuffer::CreateImGuiTextures()
    {
        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
        uint32_t framesInFlight = rendererAPI.GetFramesInFlight();

        for (uint32_t attachmentIndex = 0; attachmentIndex < m_ColorAttachmentSpecifications.size(); ++attachmentIndex)
        {
            if (m_ColorAttachmentSpecifications[attachmentIndex].ImGuiPresentable)
            {
                m_ImGuiTextures[attachmentIndex].reserve(framesInFlight);

                for (uint32_t frameIndex = 0; frameIndex < framesInFlight; ++frameIndex)
                {
                    m_ImGuiTextures[attachmentIndex].emplace_back(ImGui_ImplVulkan_AddTexture(
                        *m_FramebufferColorImageViews[attachmentIndex][frameIndex],
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                    ));
                }
            }
        }
    }

    void VulkanFramebuffer::RemoveImGuiTextures()
    {
        if (m_ImGuiTextures.empty())
        {
            return;
        }

        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
        uint32_t framesInFlight = rendererAPI.GetFramesInFlight();

        for (auto& [attachmentIndex, imGuiTextures] : m_ImGuiTextures)
        {
            for (uint32_t frameIndex = 0; frameIndex < framesInFlight; ++frameIndex)
            {
                if (imGuiTextures[frameIndex] != VK_NULL_HANDLE)
                {
                    ImGui_ImplVulkan_RemoveTexture(imGuiTextures[frameIndex]);
                    imGuiTextures[frameIndex] = VK_NULL_HANDLE;
                }
            }
        }

        m_ImGuiTextures.clear();
    }

	void VulkanFramebuffer::Invalidate()
	{
		const VulkanContext&     context     = static_cast<const VulkanContext&>    (Renderer::GetGraphicsContext());
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
        const vk::raii::Device&         device                 = context    .GetDevice();
        const vk::raii::PhysicalDevice& physicalDevice         = context    .GetPhysicalDevice();
        const vk::SurfaceFormatKHR&     swapChainSurfaceFormat = context    .GetSwapChainSurfaceFormat();
		      uint32_t                  framesInFlight         = rendererAPI.GetFramesInFlight();

        Reset();

		m_FramebufferColorImages    .resize(m_ColorAttachmentSpecifications.size());
		m_FramebufferColorMemories  .resize(m_ColorAttachmentSpecifications.size());
		m_FramebufferColorImageViews.resize(m_ColorAttachmentSpecifications.size());

		for (uint32_t attachmentIndex = 0; attachmentIndex < m_ColorAttachmentSpecifications.size(); ++attachmentIndex)
		{
			m_FramebufferColorImages    [attachmentIndex].reserve(framesInFlight);
			m_FramebufferColorMemories  [attachmentIndex].reserve(framesInFlight);
			m_FramebufferColorImageViews[attachmentIndex].reserve(framesInFlight);

            if (m_ColorAttachmentSpecifications[attachmentIndex].CPUReadable)
            {
                m_PixelReadRequests         [attachmentIndex].resize(framesInFlight);

                m_FramebufferStagingBuffers [attachmentIndex].reserve(framesInFlight);
                m_FramebufferStagingMemories[attachmentIndex].reserve(framesInFlight);
            }

            if (m_ColorAttachmentSpecifications[attachmentIndex].ImGuiPresentable && m_ImGuiTexturesInitialized)
            {
                m_ImGuiTextures[attachmentIndex].reserve(framesInFlight);
            }

			for (uint32_t frameIndex = 0; frameIndex < framesInFlight; ++frameIndex)
            {
                // Color
                vk::ImageCreateInfo colorImageInfo{
                    .imageType     = vk::ImageType::e2D,
                    .format        = Utils::AtlasFBTextureFormatToVkFormat(m_ColorAttachmentSpecifications[attachmentIndex].TextureFormat),
                    .extent        = { m_Specification.Width, m_Specification.Height, 1 },
                    .mipLevels     = 1,
                    .arrayLayers   = 1,
                    .samples       = vk::SampleCountFlagBits::e1,
                    .tiling        = vk::ImageTiling::eOptimal,
                    .usage         = vk::ImageUsageFlagBits::eColorAttachment | Utils::AtlasFBUsageToVkImageUsageFlags(m_ColorAttachmentSpecifications[attachmentIndex].TextureUsage),
                    .sharingMode   = vk::SharingMode::eExclusive,
                    .initialLayout = vk::ImageLayout::eUndefined
                };

                m_FramebufferColorImages[attachmentIndex].emplace_back(device, colorImageInfo);

                vk::MemoryRequirements colorMemReqs = m_FramebufferColorImages[attachmentIndex][frameIndex].getMemoryRequirements();
                vk::MemoryAllocateInfo colorAllocInfo{
                    .allocationSize  = colorMemReqs.size,
                    .memoryTypeIndex = VulkanUtils::FindMemoryType(physicalDevice, colorMemReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
                };

                m_FramebufferColorMemories[attachmentIndex].emplace_back(device, colorAllocInfo);
                m_FramebufferColorImages[attachmentIndex][frameIndex].bindMemory(*m_FramebufferColorMemories[attachmentIndex][frameIndex], 0);

                vk::ImageViewCreateInfo colorViewInfo{
                    .image            = *m_FramebufferColorImages[attachmentIndex][frameIndex],
                    .viewType         = vk::ImageViewType::e2D,
                    .format           = Utils::AtlasFBTextureFormatToVkFormat(m_ColorAttachmentSpecifications[attachmentIndex].TextureFormat),
                    .subresourceRange = {
                        .aspectMask     = vk::ImageAspectFlagBits::eColor,
                        .baseMipLevel   = 0,
                        .levelCount     = 1,
                        .baseArrayLayer = 0,
                        .layerCount     = 1
                    }
                };

                m_FramebufferColorImageViews[attachmentIndex].emplace_back(device, colorViewInfo);

                if (m_ColorAttachmentSpecifications[attachmentIndex].CPUReadable)
                {
                    vk::BufferCreateInfo bufferInfo{
                        .size        = Utils::AtlasFBTextureFormatToBytes(m_ColorAttachmentSpecifications[attachmentIndex].TextureFormat),
                        .usage       = vk::BufferUsageFlagBits::eTransferDst,
                        .sharingMode = vk::SharingMode::eExclusive
                    };
                    m_FramebufferStagingBuffers[attachmentIndex].emplace_back(device, bufferInfo);

                    vk::MemoryRequirements memReqs = m_FramebufferStagingBuffers[attachmentIndex][frameIndex].getMemoryRequirements();
                    vk::MemoryAllocateInfo allocInfo{
                        .allocationSize  = memReqs.size,
                        .memoryTypeIndex = VulkanUtils::FindMemoryType(
                            physicalDevice,
                            memReqs.memoryTypeBits,
                            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
                        )
                    };
                    m_FramebufferStagingMemories[attachmentIndex].emplace_back(device, allocInfo);
                    m_FramebufferStagingBuffers[attachmentIndex][frameIndex].bindMemory(*m_FramebufferStagingMemories[attachmentIndex][frameIndex], 0);

                }

                if (m_ColorAttachmentSpecifications[attachmentIndex].ImGuiPresentable && m_ImGuiTexturesInitialized)
                {
                    m_ImGuiTextures[attachmentIndex].emplace_back(ImGui_ImplVulkan_AddTexture(
                        *m_FramebufferColorImageViews[attachmentIndex][frameIndex],
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                    ));
                }
            }
		}

		m_FramebufferDepthImage    .reserve(framesInFlight);
        m_FramebufferDepthMemory   .reserve(framesInFlight);
        m_FramebufferDepthImageView.reserve(framesInFlight);

        for (uint32_t frameIndex = 0; frameIndex < framesInFlight; ++frameIndex)
        {
            // Depth
            vk::ImageCreateInfo depthImageInfo{
                .imageType     = vk::ImageType::e2D,
                .format        = Utils::AtlasFBTextureFormatToVkFormat(m_DepthAttachmentSpecification.TextureFormat),
                .extent        = { m_Specification.Width, m_Specification.Height, 1 },
                .mipLevels     = 1,
                .arrayLayers   = 1,
                .samples       = vk::SampleCountFlagBits::e1,
                .tiling        = vk::ImageTiling::eOptimal,
                .usage         = vk::ImageUsageFlagBits::eDepthStencilAttachment | Utils::AtlasFBUsageToVkImageUsageFlags(m_DepthAttachmentSpecification.TextureUsage),
                .sharingMode   = vk::SharingMode::eExclusive,
                .initialLayout = vk::ImageLayout::eUndefined
            };

            m_FramebufferDepthImage.emplace_back(device, depthImageInfo);

            vk::MemoryRequirements depthMemReqs = m_FramebufferDepthImage[frameIndex].getMemoryRequirements();
            vk::MemoryAllocateInfo depthAllocInfo{
                .allocationSize  = depthMemReqs.size,
                .memoryTypeIndex = VulkanUtils::FindMemoryType(physicalDevice, depthMemReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
            };

            m_FramebufferDepthMemory.emplace_back(device, depthAllocInfo);
            m_FramebufferDepthImage[frameIndex].bindMemory(*m_FramebufferDepthMemory[frameIndex], 0);

            vk::ImageViewCreateInfo depthViewInfo{
                .image            = *m_FramebufferDepthImage[frameIndex],
                .viewType         = vk::ImageViewType::e2D,
                .format           = Utils::AtlasFBTextureFormatToVkFormat(m_DepthAttachmentSpecification.TextureFormat),
                .subresourceRange = {
                    .aspectMask     = vk::ImageAspectFlagBits::eDepth,
                    .baseMipLevel   = 0,
                    .levelCount     = 1,
                    .baseArrayLayer = 0,
                    .layerCount     = 1
                }
            };

            m_FramebufferDepthImageView.emplace_back(device, depthViewInfo);
        }
	}

    void VulkanFramebuffer::Resize(uint32_t width, uint32_t height)
    {
        m_FramebufferResized = true;
        m_FramebufferNewSize  = { width, height };
    }

    void VulkanFramebuffer::RequestPixelRead(uint32_t attachmentIndex, int x, int y, std::function<void(const PixelValue&)> callback)
    {
        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
        uint32_t frameIndex = rendererAPI.GetFrameIndex();

        if (m_PixelReadRequests.find(attachmentIndex) == m_PixelReadRequests.end())
        {
            ATLAS_CORE_ERROR("Framebuffer attachement {0} has not been initialized for reading.", attachmentIndex);
        }

        auto& readback = m_PixelReadRequests[attachmentIndex][frameIndex];
        readback.x         = x;
        readback.y         = y;
        readback.callback  = std::move(callback);
        readback.requested = true;
        readback.completed = false;
    }

    void VulkanFramebuffer::HandlePixelReadRequested(const vk::CommandBuffer& commandBuffer, uint32_t attachmentIndex, uint32_t frameIndex)
    {
        if (m_PixelReadRequests.find(attachmentIndex) == m_PixelReadRequests.end())
        {
            return;
        }

        auto& request = m_PixelReadRequests[attachmentIndex][frameIndex];
        if (!request.requested || m_Specification.Width <= 0 || m_Specification.Height <= 0)
        {
            return;
        }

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
            .imageOffset = { request.x, static_cast<int32_t>(m_Specification.Height - request.y - 1), 0 },
            .imageExtent = { 1, 1, 1 }
        };

        commandBuffer.copyImageToBuffer(
            *m_FramebufferColorImages[attachmentIndex][frameIndex],
            vk::ImageLayout::eTransferSrcOptimal,
            *m_FramebufferStagingBuffers[attachmentIndex][frameIndex],
            copyRegion
        );

        request.requested = false;
        request.completed = true;
    }

    void VulkanFramebuffer::HandlePixelReadCompleted(uint32_t attachmentIndex, uint32_t frameIndex)
    {
        if (m_PixelReadRequests.find(attachmentIndex) == m_PixelReadRequests.end())
        {
            return;
        }

        auto& request = m_PixelReadRequests[attachmentIndex][frameIndex];

        if (!request.completed)
        {
            return;
        }

        uint32_t byteSize = Utils::AtlasFBTextureFormatToBytes(m_ColorAttachmentSpecifications[attachmentIndex].TextureFormat);
        std::array<std::byte, sizeof(PixelValue)> stagingBytes{};

        if (byteSize > 0 && byteSize <= stagingBytes.size())
        {
            void* mapped = m_FramebufferStagingMemories[attachmentIndex][frameIndex].mapMemory(0, byteSize);
            std::memcpy(stagingBytes.data(), mapped, byteSize);
            m_FramebufferStagingMemories[attachmentIndex][frameIndex].unmapMemory();
        }

        request.completed = false;

        if (request.callback)
        {
            auto callback = std::move(request.callback);
            request.callback = nullptr;
            callback(UnpackToPixelValue(m_ColorAttachmentSpecifications[attachmentIndex].TextureFormat, stagingBytes.data()));
        }
    }

    Framebuffer::PixelValue VulkanFramebuffer::UnpackToPixelValue(FramebufferTextureFormat format, const void* data)
    {
        switch (format)
        {
            case FramebufferTextureFormat::RGBA8:
            {
                std::array<uint8_t, 4> rgba{};
                std::memcpy(rgba.data(), data, sizeof(rgba));
                return rgba;
            }
            case FramebufferTextureFormat::RGBA16:
            case FramebufferTextureFormat::RGBA16F:
            {
                std::array<uint16_t, 4> rgba16{};
                std::memcpy(rgba16.data(), data, sizeof(rgba16));
                return rgba16;
            }
            case FramebufferTextureFormat::RED32I:
            {
                int32_t value{};
                std::memcpy(&value, data, sizeof(value));
                return value;
            }
            case FramebufferTextureFormat::RED32F:
            case FramebufferTextureFormat::DEPTH32F:
            {
                float value{};
                std::memcpy(&value, data, sizeof(value));
                return value;
            }
            case FramebufferTextureFormat::DEPTH24_STENCIL8:
            {
                uint32_t packed{};
                std::memcpy(&packed, data, sizeof(packed));
                return std::pair<uint32_t, uint8_t>{
                    packed & 0x00FFFFFFu,
                    static_cast<uint8_t>((packed >> 24) & 0xFFu)
                };
            }
            case FramebufferTextureFormat::DEPTH32F_STENCIL8:
            {
                const auto* bytes = static_cast<const uint8_t*>(data);
                float depth{};
                std::memcpy(&depth, bytes, sizeof(depth));
                return std::pair<float, uint8_t>{ depth, bytes[4] };
            }
            case FramebufferTextureFormat::None:
            default:
                return std::monostate{};
        }
    }

	void VulkanFramebuffer::EnableAllAttachments()
	{
        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		uint32_t frameIndex    = rendererAPI.GetFrameIndex();
        auto     commandBuffer = rendererAPI.GetCurrentCommandBuffer();

        if (m_FramebufferResized)
        {
            Init(m_FramebufferNewSize.first, m_FramebufferNewSize.second);
            m_FramebufferResized = false;
        }

        std::vector<vk::RenderingAttachmentInfo> colorAttachments;
        colorAttachments.reserve(m_ColorAttachmentSpecifications.size());

		for (uint32_t attachmentIndex = 0; attachmentIndex < m_ColorAttachmentSpecifications.size(); ++attachmentIndex)
		{
            HandlePixelReadCompleted(attachmentIndex, frameIndex);

            VulkanUtils::TransitionImageLayout(
                commandBuffer,
                *m_FramebufferColorImages[attachmentIndex][frameIndex],
                vk::ImageLayout::eUndefined,
                vk::ImageLayout::eColorAttachmentOptimal,
                {},
                vk::AccessFlagBits2::eColorAttachmentWrite,
                vk::PipelineStageFlagBits2::eTopOfPipe,
                vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                vk::ImageAspectFlagBits::eColor
            );

            vk::ClearValue clearColor = vk::ClearColorValue(
                m_ColorAttachmentSpecifications[attachmentIndex].TextureClear.r,
                m_ColorAttachmentSpecifications[attachmentIndex].TextureClear.g,
                m_ColorAttachmentSpecifications[attachmentIndex].TextureClear.b,
                m_ColorAttachmentSpecifications[attachmentIndex].TextureClear.a
            );

            vk::RenderingAttachmentInfo colorAttachmentInfo = {
                .imageView   = *m_FramebufferColorImageViews[attachmentIndex][frameIndex],
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp      = vk::AttachmentLoadOp::eClear,
                .storeOp     = vk::AttachmentStoreOp::eStore,
                .clearValue  = clearColor
            };

            colorAttachments.push_back(colorAttachmentInfo);
		}

        VulkanUtils::TransitionImageLayout(
            commandBuffer,
            *m_FramebufferDepthImage[frameIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth
        );

        vk::ClearValue clearDepth = vk::ClearColorValue(
            m_DepthAttachmentSpecification.TextureClear.r,
            m_DepthAttachmentSpecification.TextureClear.g,
            m_DepthAttachmentSpecification.TextureClear.b,
            m_DepthAttachmentSpecification.TextureClear.a
        );

        vk::RenderingAttachmentInfo depthAttachmentInfo = {
            .imageView   = *m_FramebufferDepthImageView[frameIndex],
            .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eDontCare,
            .clearValue  = clearDepth
        };

        // Rendering info
        vk::RenderingInfo renderingInfo = {
            .renderArea = {
                .offset = { 0, 0 },
                .extent = { m_Specification.Width, m_Specification.Height }
        },
            .layerCount           = 1,
            .colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size()),
            .pColorAttachments    = colorAttachments.data(),
            .pDepthAttachment     = &depthAttachmentInfo
        };

        // TODO: Move outside of framebuffer?
        commandBuffer.beginRendering(renderingInfo);
	}

    void VulkanFramebuffer::DisableAllAttachments()
    {
        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const uint32_t          frameIndex    = rendererAPI.GetFrameIndex();
              vk::CommandBuffer commandBuffer = rendererAPI.GetCurrentCommandBuffer();

        for (uint32_t attachmentIndex = 0; attachmentIndex < m_ColorAttachmentSpecifications.size(); ++attachmentIndex)
        {
            VulkanUtils::TransitionImageLayout(
                commandBuffer,
                *m_FramebufferColorImages[attachmentIndex][frameIndex],
                vk::ImageLayout::eColorAttachmentOptimal,
                Utils::AtlasFBUsageToVkImageLayout(m_ColorAttachmentSpecifications[attachmentIndex].TextureUsage),
                vk::AccessFlagBits2::eColorAttachmentWrite,
                Utils::AtlasFBUsageToVkAccessFlagBits2(m_ColorAttachmentSpecifications[attachmentIndex].TextureUsage),
                vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                Utils::AtlasFBUsageToVkPipelineStageFlagBits2(m_ColorAttachmentSpecifications[attachmentIndex].TextureUsage),
                vk::ImageAspectFlagBits::eColor
            );

            HandlePixelReadRequested(commandBuffer, attachmentIndex, frameIndex);
        }
    }

    void* VulkanFramebuffer::GetColorAttachmentRendererID(uint32_t index)
    {
        ATLAS_CORE_ASSERT(m_ColorAttachmentSpecifications[index].ImGuiPresentable && ImGuiLayer::s_Initialized);

        const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
        uint32_t frameIndex = rendererAPI.GetFrameIndex();

        if (!m_ImGuiTexturesInitialized)
        {
            CreateImGuiTextures();
            m_ImGuiTexturesInitialized = true;
        }

        return reinterpret_cast<void*>(m_ImGuiTextures[index][frameIndex]);
    }
}