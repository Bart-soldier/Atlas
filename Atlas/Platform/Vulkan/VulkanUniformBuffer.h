#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Renderer/UniformBuffer.h"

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

		const vk::raii::DescriptorSet& GetDescriptorSet(uint32_t frameIndex) const { return m_DescriptorSets[frameIndex]; }

	private:
		std::vector<vk::raii::Buffer>       m_UniformBuffers;
		std::vector<vk::raii::DeviceMemory> m_UniformBuffersMemory;
		std::vector<void*>                  m_UniformBuffersMapped;

		std::vector<vk::raii::DescriptorSet> m_DescriptorSets;

		void CreateDescriptorSets(uint32_t size, uint32_t binding);
	};
}