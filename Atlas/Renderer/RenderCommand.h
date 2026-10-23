#pragma once

#include "Atlas/Renderer/RendererAPI.h"

namespace Atlas
{
	class RenderCommand
	{
	public:
		static void Init()
		{
			s_RendererAPI->Init();
		}

		static void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
		{
			s_RendererAPI->SetViewport(x, y, width, height);
		}

		static RendererAPI::API GetAPI()
		{
			return RendererAPI::GetAPI();
		}


	private:
		static std::unique_ptr<RendererAPI> s_RendererAPI;
	};
}
