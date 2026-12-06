#pragma once

#include "Atlas/src/Renderer/Texture.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <stb_image.h>

namespace Atlas
{
	class VulkanTexture2D : public Texture2D
	{
	public:
		VulkanTexture2D(const TextureSpecification& specification, uint32_t binding, void* data);
		VulkanTexture2D(const std::filesystem::path& path, uint32_t binding, const bool generateMips = true, const bool flipOnLoad = true);
		virtual ~VulkanTexture2D();

		virtual const TextureSpecification&  GetSpecification() const override { return m_Specification; }
		virtual const uint32_t&              GetWidth()         const override { return m_Specification.Width; }
		virtual const uint32_t&              GetHeight()        const override { return m_Specification.Height; }
		virtual const std::filesystem::path& GetPath()          const override { return m_Path; }
		virtual const uint32_t&              GetBinding()       const override { return m_LayoutBinding.binding; }
		virtual const uint32_t&              GetRendererID()    const override { return m_RendererID; }

		virtual bool IsLoaded() const override { return m_IsLoaded; }

		virtual bool operator==(const Texture& other) const override
		{
			return m_RendererID == other.GetRendererID();
		};

		const vk::DescriptorSetLayoutBinding& GetLayoutBinding() const { return m_LayoutBinding; }
		const vk::raii::ImageView&            GetImageView()     const { return m_ImageView; }
		const vk::raii::Sampler&              GetSampler()       const { return m_Sampler; }

	private:
		void CreateStorage(void* data);
		void CreateImageView();
		void CreateSampler();

		void TransitionImageLayout(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Image& image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout);
		void CopyBufferToImage(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Buffer& buffer, vk::raii::Image& image, uint32_t width, uint32_t height);

		TextureSpecification m_Specification;
		uint32_t m_RendererID;

		std::filesystem::path m_Path;
		bool m_IsLoaded = false;

		vk::raii::Image        m_Image       = nullptr;
		vk::raii::DeviceMemory m_ImageMemory = nullptr;
		vk::raii::ImageView    m_ImageView   = nullptr;
		vk::raii::Sampler      m_Sampler     = nullptr;

		vk::DescriptorSetLayoutBinding m_LayoutBinding;
	};
}
