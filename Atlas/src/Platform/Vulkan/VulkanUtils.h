#pragma once

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Platform/Vulkan/VulkanContext.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas::VulkanUtils
{
	constexpr uint32_t InvalidRendererID = 0;

	inline uint32_t GenerateRendererID()
	{
		static std::atomic<uint32_t> s_NextID{ 1 };
		return s_NextID.fetch_add(1, std::memory_order_relaxed);
	}

	inline uint32_t FindMemoryType(
		const vk::raii::PhysicalDevice& physicalDevice,
		      uint32_t                  typeFilter,
		      vk::MemoryPropertyFlags   properties)
	{
		vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; ++i)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		ATLAS_CORE_CRITICAL("Failed to find suitable memory type! typeFilter={:#x}, properties={}",
			typeFilter, vk::to_string(properties));
		throw std::runtime_error("Failed to find suitable Vulkan memory type!");
	}

	inline vk::Format FindSupportedFormat(
		const vk::raii::PhysicalDevice& physicalDevice,
		const std::vector<vk::Format>&  candidates,
		      vk::ImageTiling           tiling,
		      vk::FormatFeatureFlags    features)
	{
		for (const auto format : candidates)
		{
			vk::FormatProperties props = physicalDevice.getFormatProperties(format);

			if (((tiling == vk::ImageTiling::eLinear)  && ((props.linearTilingFeatures  & features) == features)) ||
				((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features)))
			{
				return format;
			}
		}

		ATLAS_CORE_CRITICAL("Failed to find supported format!");
		throw std::runtime_error("Failed to find supported format!");
	}

	inline void TransitionImageLayout(
		const vk::CommandBuffer&      commandBuffer,
		const vk::Image&              image,
			  vk::ImageLayout         oldLayout,
			  vk::ImageLayout         newLayout,
			  vk::AccessFlags2        srcAccessMask,
			  vk::AccessFlags2        dstAccessMask,
			  vk::PipelineStageFlags2 srcStageMask,
			  vk::PipelineStageFlags2 dstStageMask,
			  vk::ImageAspectFlags    imageAspectFlags,
			  uint32_t                mipLevels  = 1,
			  uint32_t                layerCount = 1)
	{
		vk::ImageMemoryBarrier2 barrier{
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
				.levelCount     = mipLevels,
				.baseArrayLayer = 0,
				.layerCount     = layerCount
			}
		};

		vk::DependencyInfo depInfo{
			.dependencyFlags         = {},
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers    = &barrier
		};

		commandBuffer.pipelineBarrier2(depInfo);
	}

	inline vk::DependencyInfo MakeImageDependencyInfo(const vk::ImageMemoryBarrier2& barrier)
	{
		return {
			.dependencyFlags         = {},
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers    = &barrier
		};
	}

	inline std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> CreateBuffer(
		const vk::raii::Device&        device,
		const vk::raii::PhysicalDevice physicalDevice,
		      vk::DeviceSize           size,
		      vk::BufferUsageFlags     usage,
		      vk::MemoryPropertyFlags  properties)
	{
		vk::BufferCreateInfo bufferInfo{
			.size        = size,
			.usage       = usage,
			.sharingMode = vk::SharingMode::eExclusive
		};
		vk::raii::Buffer buffer = vk::raii::Buffer(device, bufferInfo);

		vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();

		vk::MemoryAllocateInfo memoryAllocateInfo{
			.allocationSize  = memRequirements.size,
			.memoryTypeIndex = FindMemoryType(physicalDevice, memRequirements.memoryTypeBits, properties)
		};

		vk::raii::DeviceMemory bufferMemory = vk::raii::DeviceMemory(device, memoryAllocateInfo);

		buffer.bindMemory(*bufferMemory, 0);

		return { std::move(buffer), std::move(bufferMemory) };
	}

	inline vk::raii::CommandBuffer BeginSingleTimeCommands(
		const vk::raii::Device&      device,
		const vk::raii::CommandPool& commandPool)
	{
		vk::CommandBufferAllocateInfo allocInfo {
			.commandPool        = commandPool,
			.level              = vk::CommandBufferLevel::ePrimary,
			.commandBufferCount = 1
		};

		vk::raii::CommandBuffer commandBuffer = std::move(device.allocateCommandBuffers(allocInfo).front());

		commandBuffer.begin({.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit });

		return std::move(commandBuffer);
	}

	inline void EndSingleTimeCommands(
		const vk::raii::Device&        device,
		const vk::raii::Queue&         graphicsQueue,
		      vk::raii::CommandBuffer& commandBuffer)
	{
		commandBuffer.end();

		vk::raii::Fence fence(device, vk::FenceCreateInfo());
		graphicsQueue.submit(
			vk::SubmitInfo {
				.commandBufferCount = 1,
				.pCommandBuffers    = &*commandBuffer
			},
			*fence);
		device.waitForFences(*fence, vk::True, UINT64_MAX);
	}
}