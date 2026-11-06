#pragma once

#include "Atlas/atlaspch.h"

namespace Atlas
{
	class RendererAPI
	{
	public:
		virtual ~RendererAPI() = default;

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
	
		virtual void DrawFrame         () = 0;
		virtual void WaitIdle          () = 0;
		virtual void FramebufferResized() = 0;
	};
}
