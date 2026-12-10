#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanDescriptor.h"

#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Atlas/src/Platform/Vulkan/VulkanTexture.h"

#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/src/Platform/Vulkan/VulkanDescriptorAllocator.h"

namespace Atlas
{
	VulkanDescriptor::VulkanDescriptor(
		const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
		const std::vector<std::shared_ptr<Texture2D>>&     textures)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		VulkanRendererAPI& rendererAPI = static_cast<VulkanRendererAPI&>(Renderer::GetRendererAPI());
		VulkanDescriptorAllocator& allocator = rendererAPI.GetDescriptorAllocator();
		const uint32_t framesInFlight        = rendererAPI.GetFramesInFlight();

		std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
		layoutBindings.reserve(uniformBuffers.size() + (textures.empty() ? 0 : 1));

		// TODO: Generalize for a "bindable object"?
        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

            layoutBindings.push_back(vkUniformBuffer.GetLayoutBinding());
        }

		if (!textures.empty())
		{
			const auto& vkTexture = static_cast<const VulkanTexture2D&>(*textures.front());

			vk::DescriptorSetLayoutBinding textureBinding = vkTexture.GetLayoutBinding();
			textureBinding.descriptorCount = textures.size();

			layoutBindings.push_back(textureBinding);
		}

		std::vector<vk::DescriptorBindingFlags> bindingFlags(layoutBindings.size());
		if (!textures.empty())
		{
			bindingFlags.back() = vk::DescriptorBindingFlagBits::eUpdateAfterBind;
		}

		vk::DescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo {
			.bindingCount  = static_cast<uint32_t>(bindingFlags.size()),
			.pBindingFlags = bindingFlags.data()
		};

		vk::StructureChain<vk::DescriptorSetLayoutCreateInfo, vk::DescriptorSetLayoutBindingFlagsCreateInfo> layoutInfoChain = {
			{
				.flags        = textures.empty() ? vk::DescriptorSetLayoutCreateFlags{} : vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool,
				.bindingCount = static_cast<uint32_t>(layoutBindings.size()),
				.pBindings    = layoutBindings.data()
			},
			bindingFlagsInfo
		};
		m_Layout = vk::raii::DescriptorSetLayout(device, layoutInfoChain.get<vk::DescriptorSetLayoutCreateInfo>());

		std::vector<vk::DescriptorSetLayout> layouts(framesInFlight, *m_Layout);
		m_Sets = allocator.Allocate(layouts);

		m_BoundTextures.assign(
			framesInFlight,
			std::vector<std::shared_ptr<Texture2D>>(textures.size(), nullptr)
		);

		for (uint32_t i = 0; i < framesInFlight; ++i)
		{
			std::vector<vk::WriteDescriptorSet> descriptorWrite;
			descriptorWrite.reserve(uniformBuffers.size() + (textures.empty() ? 0 : 1));

			std::vector<vk::DescriptorBufferInfo> bufferInfos;
			bufferInfos.reserve(uniformBuffers.size());

			std::vector<vk::DescriptorImageInfo> imageInfos;
			imageInfos.reserve(textures.size());

			for (const auto& uniformBuffer : uniformBuffers)
			{
				const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

				bufferInfos.push_back({
					.buffer = vkUniformBuffer.GetBuffer(i),
					.offset = 0,
					.range  = vkUniformBuffer.GetSize()
				});

				descriptorWrite.push_back({
					.dstSet          = m_Sets[i],
					.dstBinding      = vkUniformBuffer.GetBinding(),
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType  = vk::DescriptorType::eUniformBuffer,
					.pBufferInfo     = &bufferInfos.back()
				});
			}

			if (!textures.empty())
			{
				const auto& fallbackTexture = static_cast<const VulkanTexture2D&>(*textures.front());

				for (uint32_t slot = 0; slot < textures.size(); ++slot)
				{
					const auto& vkTexture = static_cast<const VulkanTexture2D&>(*textures[slot]);
					imageInfos.push_back({
						.sampler     = vkTexture.GetSampler(),
						.imageView   = vkTexture.GetImageView(),
						.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
					});

					m_BoundTextures[i][slot] = textures[slot];
				}

				descriptorWrite.push_back({
					.dstSet          = m_Sets[i],
					.dstBinding      = fallbackTexture.GetBinding(),
					.dstArrayElement = 0,
					.descriptorCount = static_cast<uint32_t>(textures.size()),
					.descriptorType  = vk::DescriptorType::eCombinedImageSampler,
					.pImageInfo      = imageInfos.data()
				});
			}

			device.updateDescriptorSets(descriptorWrite, {});
		}
	}

	void VulkanDescriptor::UpdateTextureSlot(uint32_t frameIndex, uint32_t slot, const std::shared_ptr<Texture2D>& texture)
	{
		if (m_BoundTextures[frameIndex][slot] == texture)
		{
			return;
		}
		else
		{
			m_BoundTextures[frameIndex][slot] = texture;
		}

		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		const auto& vkTexture = static_cast<const VulkanTexture2D&>(*texture);

		vk::DescriptorImageInfo imageInfo{
			.sampler     = vkTexture.GetSampler(),
			.imageView   = vkTexture.GetImageView(),
			.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
		};

		vk::WriteDescriptorSet write{
			.dstSet          = m_Sets[frameIndex],
			.dstBinding      = vkTexture.GetBinding(),
			.dstArrayElement = slot,
			.descriptorCount = 1,
			.descriptorType  = vk::DescriptorType::eCombinedImageSampler,
			.pImageInfo      = &imageInfo
		};

		device.updateDescriptorSets(write, {});
	}
}
