#pragma once

#include "Atlas/src/Renderer/Descriptor.h"

#include "Atlas/src/Platform/Vulkan/VulkanDescriptorAllocator.h"
#include "Atlas/src/Platform/Vulkan/VulkanTexture.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanDescriptor : public Descriptor
	{
	public:
		VulkanDescriptor(
			const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
			const std::vector<std::shared_ptr<Texture2D>>&     textures);

		virtual void UpdateTextureSlot(uint32_t frameIndex, uint32_t slot, const std::shared_ptr<Texture2D>& texture) override;

		const vk::raii::DescriptorSetLayout& GetLayout()         const { return m_Layout; }
		const vk::raii::DescriptorSet&       Get(uint32_t index) const { return m_Sets[index]; }

	private:
		vk::raii::DescriptorSetLayout m_Layout = nullptr;

		std::vector<vk::raii::DescriptorSet> m_Sets;
		std::vector<std::vector<std::shared_ptr<Texture2D>>> m_BoundTextures;
	};
}
