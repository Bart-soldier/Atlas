#pragma once

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/GraphicsPipeline.h"
#include "Atlas/Renderer/Descriptor.h"

namespace Atlas
{
	class RendererAPI
	{
	public:
		virtual ~RendererAPI() = default;

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
	
		virtual void WaitIdle          () = 0;
		virtual void FramebufferResized() = 0;

		virtual void BeginRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) = 0;
		virtual void EndRenderingPass() = 0;
		virtual void BeginEditorRenderingPass(const GraphicsPipeline& graphicsPipeline, const Descriptor& descriptor) = 0;
		virtual void EndEditorScenePass() = 0;
		virtual void SubmitEditorFrame(bool hasImGuiDrawData) = 0;

		virtual void* GetViewportTexture()   const = 0;
		virtual void* GetViewportImageView() const = 0;
		virtual void SetViewportTexture(void* texture) = 0;

		virtual void Draw(
			const VertexBuffer& vertexBuffer,
			const IndexBuffer&  indexBuffer) = 0;
	};
}
