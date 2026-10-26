#pragma once

#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/RendererAPI.h"

namespace Atlas
{
	class VulkanRendererAPI : public RendererAPI
	{
	public:
		VulkanRendererAPI();

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
	};
}
