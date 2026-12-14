#pragma once

#include "Atlas/src/Renderer/Buffer.h"
#include "Atlas/src/Renderer/GraphicsPipeline.h"
#include "Atlas/src/Renderer/Descriptor.h"

namespace Atlas
{
	class RendererAPI
	{
	public:
		virtual ~RendererAPI() = default;

		virtual bool  ResizeFramebuffer(uint32_t width, uint32_t height)       = 0;
		virtual void* GetFramebuffer()                                   const = 0;
		virtual void  SetFramebuffer(void* framebuffer)                        = 0;

		virtual void RequestEntityReadback(int32_t x, int32_t y, std::function<void(int32_t)> onComplete = nullptr) = 0;

		virtual void WaitIdle     () = 0;
		virtual void WindowResized() = 0;

		virtual void BeginGraphicsRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) = 0;
		virtual void EndGraphicsRenderingPass()                                                                         = 0;
		virtual void BeginImGuiRenderingPass()                                                                          = 0;
		virtual void EndImGuiRenderingPass()                                                                            = 0;

		virtual void DrawIndexed(
			const VertexBuffer& vertexBuffer,
			const IndexBuffer&  indexBuffer,
			uint32_t            indexCount) = 0;
	};
}
