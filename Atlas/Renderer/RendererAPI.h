#pragma once

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"

namespace Atlas
{
	class RendererAPI
	{
	public:
		virtual ~RendererAPI() = default;

		virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
	
		virtual void WaitIdle          () = 0;
		virtual void FramebufferResized() = 0;

		virtual void BeginRenderPass() = 0;
		virtual void EndSceneRenderPass() = 0;
		virtual void BeginImGuiRenderPass() = 0;
		virtual void EndRenderPass()   = 0;
		virtual void* GetViewportTexture() const = 0;
		virtual void* GetViewportImageView() const = 0;
		virtual void SetViewportTexture(void* texture) = 0;

		virtual void Draw(
			const std::shared_ptr<VertexBuffer> & vertexBuffer,
			const std::shared_ptr<IndexBuffer>  & indexBuffer,
			const std::shared_ptr<UniformBuffer>& uniformBuffer) = 0;
	};
}
