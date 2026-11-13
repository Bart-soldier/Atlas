#pragma once

#include "Atlas/atlaspch.h"

namespace Atlas
{
	class GraphicsContext;
	class RendererAPI;

	class Renderer
	{
	public:
		enum class API
		{
			None = 0,
			Vulkan = 1
		};

		Renderer(const API& api)
		{
			SetAPI(api);
		}

		static API GetAPI() { return s_API; }
		static GraphicsContext& GetGraphicsContext();

		static void SetAPI(const API& api);

		static void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height);

		static void DrawFrame();
		static void WaitIdle();
		static void FramebufferResized();

		static void DrawTriangle();

	private:
		static API s_API;

		static std::unique_ptr<GraphicsContext> s_GraphicsContext;
		static std::unique_ptr<RendererAPI>     s_RendererAPI;
	};
}
