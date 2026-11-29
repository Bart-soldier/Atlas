#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Renderer/UniformBuffer.h"
#include "Atlas/Platform/Vulkan/VulkanDescriptorSet.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanUniformBuffer : public UniformBuffer
	{
	public:
		VulkanUniformBuffer(uint32_t size, uint32_t binding);
		virtual ~VulkanUniformBuffer();

		virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) override;

		virtual uint32_t GetSize()    const override { return m_Size; }
		virtual uint32_t GetBinding() const override { return m_LayoutBinding.binding; }

		const vk::DescriptorSetLayoutBinding& GetLayoutBinding() const { return m_LayoutBinding; }
		const vk::raii::Buffer& GetBuffer(const uint32_t& index) const { return m_UniformBuffers[index]; }

	private:
		const uint32_t m_Size;

		std::vector<vk::raii::Buffer>       m_UniformBuffers;
		std::vector<vk::raii::DeviceMemory> m_UniformBuffersMemory;
		std::vector<void*>                  m_UniformBuffersMapped;

		vk::DescriptorSetLayoutBinding m_LayoutBinding;
	};
}