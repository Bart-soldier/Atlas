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

		// TODO: REMOVE
		virtual void* GetFramebuffer()                                   const = 0;
		virtual void  SetFramebuffer(void* framebuffer)                        = 0;
		// END TODO

		virtual void WaitIdle     () = 0;
		virtual void WindowResized() = 0;

		virtual void BeginGraphicsRenderingPass()                                                                                                  = 0;
		virtual void BindGraphicsPipeline(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor, uint32_t width, uint32_t height) = 0;
		virtual void EndGraphicsRenderingPass()                                                                                                    = 0;
		virtual void BeginImGuiRenderingPass()                                                                                                     = 0;
		virtual void EndImGuiRenderingPass()                                                                                                       = 0;

		virtual void DrawIndexed(
			const VertexBuffer& vertexBuffer,
			const IndexBuffer&  indexBuffer,
			uint32_t            indexCount) = 0;
	};
}
