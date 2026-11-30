#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanDescriptor.h"

#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanUniformBuffer.h"

#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorAllocator.h"

namespace Atlas
{
	VulkanDescriptor::VulkanDescriptor(const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers)
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		VulkanRendererAPI& rendererAPI = static_cast<VulkanRendererAPI&>(Renderer::GetRendererAPI());
		VulkanDescriptorAllocator& allocator = rendererAPI.GetDescriptorAllocator();
		const uint32_t framesInFlight        = rendererAPI.GetFramesInFlight();

        std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
        layoutBindings.reserve(uniformBuffers.size());

        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

            layoutBindings.push_back(vkUniformBuffer.GetLayoutBinding());
        }

        vk::DescriptorSetLayoutCreateInfo layoutInfo {
			.bindingCount = static_cast<uint32_t>(layoutBindings.size()),
			.pBindings    = layoutBindings.data()
		};
        m_Layout = vk::raii::DescriptorSetLayout(device, layoutInfo);

		std::vector<vk::DescriptorSetLayout> layouts(framesInFlight, *m_Layout);
		m_Sets = allocator.Allocate(layouts);

        for (const auto& uniformBuffer : uniformBuffers)
        {
            const auto& vkUniformBuffer = static_cast<const VulkanUniformBuffer&>(*uniformBuffer);

            for (size_t i = 0; i < framesInFlight; ++i)
            {
                UpdateDescriptorSets(
                    device,
                    static_cast<uint32_t>(i),
                    vkUniformBuffer.GetBinding(),
                    vkUniformBuffer.GetBuffer(i),
                    vkUniformBuffer.GetSize()
                );
            }
        }
	}

	void VulkanDescriptor::UpdateDescriptorSets(
		const vk::raii::Device& device,
		      uint32_t          index,
		      uint32_t          binding,
		const vk::raii::Buffer& buffer,
		      vk::DeviceSize    range
	)
	{
		vk::DescriptorBufferInfo bufferInfo {
			.buffer = buffer,
			.offset = 0,
			.range  = range
		};
		vk::WriteDescriptorSet descriptorWrite {
			.dstSet          = m_Sets.at(index),
			.dstBinding      = binding,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType  = vk::DescriptorType::eUniformBuffer,
			.pBufferInfo     = &bufferInfo
		};
		device.updateDescriptorSets(descriptorWrite, {});
	}
}
