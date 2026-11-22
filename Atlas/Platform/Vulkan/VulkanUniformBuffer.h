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

		virtual uint32_t GetSize() const override { return m_Size; }
		virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) override;

		const vk::raii::DescriptorSet& GetDescriptorSet(uint32_t frameIndex) const { return m_DescriptorSets->Get(frameIndex); }

	private:
		const uint32_t m_Size;
		const uint32_t m_Binding;

		std::vector<vk::raii::Buffer>       m_UniformBuffers;
		std::vector<vk::raii::DeviceMemory> m_UniformBuffersMemory;
		std::vector<void*>                  m_UniformBuffersMapped;

		std::unique_ptr<VulkanDescriptorSet> m_DescriptorSets;

		void CreateDescriptorSets(uint32_t size);
	};
}