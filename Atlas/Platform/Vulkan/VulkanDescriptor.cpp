#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanDescriptor.h"

#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanTexture.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"

namespace Atlas
{
	VulkanDescriptor::VulkanDescriptor(
		const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
		const std::vector<std::shared_ptr<Texture>>& textures)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		VulkanRendererAPI& rendererAPI = static_cast<VulkanRendererAPI&>(Renderer::GetRendererAPI());
		VulkanDescriptorAllocator& allocator = rendererAPI.GetDescriptorAllocator();
		const uint32_t framesInFlight        = rendererAPI.GetFramesInFlight();

        std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
        layoutBindings.reserve(uniformBuffers.size());

		// TODO: Generalize for a "bindable object"?
        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

            layoutBindings.push_back(vkUniformBuffer.GetLayoutBinding());
        }

		for (const auto& texture : textures)
		{
			const auto& vkTexture = static_cast<const VulkanTexture2D&>(*texture);

			layoutBindings.push_back(vkTexture.GetLayoutBinding());
		}

        vk::DescriptorSetLayoutCreateInfo layoutInfo {
			.bindingCount = static_cast<uint32_t>(layoutBindings.size()),
			.pBindings    = layoutBindings.data()
		};
        m_Layout = vk::raii::DescriptorSetLayout(device, layoutInfo);

		std::vector<vk::DescriptorSetLayout> layouts(framesInFlight, *m_Layout);
		m_Sets = allocator.Allocate(layouts);


		for (uint32_t i = 0; i < framesInFlight; ++i)
		{
			std::vector<vk::WriteDescriptorSet> descriptorWrite;
			descriptorWrite.reserve(uniformBuffers.size() + textures.size());

			for (const auto& uniformBuffer : uniformBuffers)
			{
				const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

                vk::DescriptorBufferInfo bufferInfo {
					.buffer = vkUniformBuffer.GetBuffer(i),
					.offset = 0,
					.range  = vkUniformBuffer.GetSize()
				};

				descriptorWrite.push_back({
					.dstSet          = m_Sets[i],
					.dstBinding      = vkUniformBuffer.GetBinding(),
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType  = vk::DescriptorType::eUniformBuffer,
					.pBufferInfo     = &bufferInfo
				});
			}

			for (const auto& texture : textures)
			{
				const auto& vkTexture = static_cast<const VulkanTexture2D&>(*texture);

				vk::DescriptorImageInfo imageInfo {
					.sampler     = vkTexture.GetSampler(),
					.imageView   = vkTexture.GetImageView(),
					.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
				};

				descriptorWrite.push_back({
					.dstSet          = m_Sets[i],
					.dstBinding      = vkTexture.GetBinding(),
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType  = vk::DescriptorType::eCombinedImageSampler,
					.pImageInfo      = &imageInfo
				});
			}

			device.updateDescriptorSets(descriptorWrite, {});
		}
	}
}
