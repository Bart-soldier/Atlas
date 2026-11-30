#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanTexture.h"

#include "Atlas/Platform/Vulkan/VulkanUtils.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace Atlas
{
	namespace Utils
	{
		inline uint32_t AtlasImageFormatToBytes(ImageFormat format)
		{
			switch (format)
			{
			case ImageFormat::R8:      return 1;
			case ImageFormat::RGB8:    return 3;
			case ImageFormat::RGBA8:   return 4;

			case ImageFormat::RG16F:   return 4;
			case ImageFormat::RGB16F:  return 6;
			case ImageFormat::RGBA16F: return 8;

			case ImageFormat::RGB32F:  return 12;
			case ImageFormat::RGBA32F: return 16;
			}

			ATLAS_CORE_ASSERT(false);
			return 0;
		}

		inline vk::Format AtlasImageFormatToVkFormat(ImageFormat format)
		{
			switch (format)
			{
			case ImageFormat::R8:      return vk::Format::eR8Srgb;

			case ImageFormat::RG16F:   return vk::Format::eR16G16Sfloat;

			case ImageFormat::RGB8:    return vk::Format::eR8G8B8Srgb;
			case ImageFormat::RGB16F:  return vk::Format::eR16G16B16Sfloat;
			case ImageFormat::RGB32F:  return vk::Format::eR32G32B32Sfloat;

			case ImageFormat::RGBA8:   return vk::Format::eR8G8B8A8Srgb;
			case ImageFormat::RGBA16F: return vk::Format::eR16G16B16A16Sfloat;
			case ImageFormat::RGBA32F: return vk::Format::eR32G32B32A32Sfloat;
			}

			ATLAS_CORE_ASSERT(false);
			return vk::Format::eUndefined;
		}
	}

	VulkanTexture2D::VulkanTexture2D(const TextureSpecification& specification)
	{

	}

	VulkanTexture2D::VulkanTexture2D(const std::filesystem::path& path, const bool generateMips, const bool flipOnLoad)
		: m_Path(path)
	{
		int width, height, channels;
		stbi_set_flip_vertically_on_load(flipOnLoad);
		stbi_uc* data = nullptr;

		data = stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha);
		//data = stbi_load(path.string().c_str(), &width, &height, &channels, 0);

		if (!data)
		{
			ATLAS_CORE_WARN("Could not load texture {0}", path.string());
			return;
		}

		m_IsLoaded = true;

		m_Specification = TextureSpecification();
		m_Specification.Width        = width;
		m_Specification.Height       = height;
		m_Specification.GenerateMips = generateMips;

		if (channels == 4)
		{
			m_Specification.Format = ImageFormat::RGBA8;
		}
		else if (channels == 3)
		{
			if (path.extension() == ".hdr")
			{
				m_Specification.Format = ImageFormat::RGB16F;
			}
			else
			{
				m_Specification.Format = ImageFormat::RGB8;
			}
		}
		else if (channels == 1)
		{
			m_Specification.Format = ImageFormat::R8;
		}
		else
		{
			m_Specification.Format = ImageFormat::None;
			ATLAS_CORE_ASSERT(false, "Format not supported!");
		}

		CreateTextureStorage(m_Specification, data);

		stbi_image_free(data);
	}

	void VulkanTexture2D::CreateTextureStorage(const TextureSpecification& specification, void* data)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device&      device              = context.GetDevice();
		const vk::raii::CommandPool& transferCommandPool = context.GetTransferCommandPool();
		const vk::raii::Queue&       queue               = context.GetQueue();

		vk::DeviceSize imageSize = specification.Width * specification.Height * Utils::AtlasImageFormatToBytes(specification.Format);

		auto [stagingBuffer, stagingBufferMemory] = Utils::CreateBuffer(
			imageSize,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);

		void* memoryData = stagingBufferMemory.mapMemory(0, imageSize);
		memcpy(memoryData, data, imageSize);
		stagingBufferMemory.unmapMemory();

		vk::ImageCreateInfo imageInfo{
			.imageType   = vk::ImageType::e2D,
			.format      = Utils::AtlasImageFormatToVkFormat(specification.Format),
			.extent      = {specification.Width, specification.Height, 1},
			.mipLevels   = 1,
			.arrayLayers = 1,
			.samples     = vk::SampleCountFlagBits::e1,
			.tiling      = vk::ImageTiling::eOptimal,
			.usage       = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
			.sharingMode = vk::SharingMode::eExclusive
		};

		m_Image = vk::raii::Image(device, imageInfo);

		vk::MemoryRequirements memRequirements = m_Image.getMemoryRequirements();
		vk::MemoryAllocateInfo allocInfo{
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = Utils::FindMemoryType(memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
		};
		m_ImageMemory = vk::raii::DeviceMemory(device, allocInfo);
		m_Image.bindMemory(m_ImageMemory, 0);

		vk::raii::CommandBuffer commandBuffer = Utils::BeginSingleTimeCommands(device, transferCommandPool);
		
		TransitionImageLayout(commandBuffer, m_Image, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);
		CopyBufferToImage(commandBuffer, stagingBuffer, m_Image, static_cast<uint32_t>(specification.Width), static_cast<uint32_t>(specification.Height));
		TransitionImageLayout(commandBuffer, m_Image, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);
		
		Utils::EndSingleTimeCommands(device, queue, commandBuffer);
	}

	void VulkanTexture2D::TransitionImageLayout(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Image& image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout)
	{
		vk::ImageMemoryBarrier barrier{
			.oldLayout           = oldLayout,
			.newLayout           = newLayout,
			.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
			.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
			.image               = image,
			.subresourceRange    = {
				.aspectMask = vk::ImageAspectFlagBits::eColor,
				.levelCount = 1,
				.layerCount = 1
			}
		};

		vk::PipelineStageFlags sourceStage;
		vk::PipelineStageFlags destinationStage;

		if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal)
		{
			barrier.srcAccessMask = {};
			barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

			sourceStage      = vk::PipelineStageFlagBits::eTopOfPipe;
			destinationStage = vk::PipelineStageFlagBits::eTransfer;
		}
		else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
		{
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

			sourceStage      = vk::PipelineStageFlagBits::eTransfer;
			destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
		}
		else
		{
			ATLAS_CORE_ERROR("Unsupported layout transition!");
		}

		commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, {}, barrier);
	}

	void VulkanTexture2D::CopyBufferToImage(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Buffer& buffer, vk::raii::Image& image, uint32_t width, uint32_t height)
	{
		vk::BufferImageCopy region{
			.bufferOffset      = 0,
			.bufferRowLength   = 0,
			.bufferImageHeight = 0,
			.imageSubresource  = {
				.aspectMask     = vk::ImageAspectFlagBits::eColor,
				.mipLevel       = 0,
				.baseArrayLayer = 0,
				.layerCount     = 1
			},
			.imageOffset = {0, 0, 0},
			.imageExtent = {width, height, 1} };

		commandBuffer.copyBufferToImage(buffer, image, vk::ImageLayout::eTransferDstOptimal, region);
	}

	void VulkanTexture2D::SetData(void* data, uint32_t size)
	{

	}
}