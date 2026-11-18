#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/Platform/Vulkan/VulkanBuffer.h"

namespace Atlas
{
	struct SimpleVertex
	{
		glm::vec3 Position;
		glm::vec4 Color;
	};

	struct RendererData
	{
		std::shared_ptr<VertexBuffer> QuadVertexBuffer;
		std::shared_ptr<IndexBuffer>  QuadIndexBuffer;
	};

	static RendererData s_RendererData;

	Renderer::API                    Renderer::s_API             = Renderer::API::None;
	std::unique_ptr<GraphicsContext> Renderer::s_GraphicsContext = nullptr;
	std::unique_ptr<RendererAPI>     Renderer::s_RendererAPI     = nullptr;

	Renderer::Renderer(const API& api)
	{
		SetAPI(api);

		Init();
	}

	Renderer::~Renderer()
	{
		Shutdown();
	}

	void Renderer::Init()
	{
		InitArrays();
	}

	void Renderer::InitArrays()
	{
		const std::vector<Vertex> vertices = {
			{{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
			{{ 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
			{{ 0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}},
			{{-0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}}
		};

		std::vector<uint32_t> indices = {
			0, 1, 2, 2, 3, 0
		};

		s_RendererData.QuadVertexBuffer = VertexBuffer::Create(vertices.data(), sizeof(vertices[0]) * vertices.size());
		s_RendererData.QuadIndexBuffer  = IndexBuffer ::Create(indices .data(), sizeof(indices [0]) * indices .size());
	}

	void Renderer::Shutdown()
	{
		s_RendererData.QuadVertexBuffer = nullptr;
		s_RendererData.QuadIndexBuffer  = nullptr;
	}

	GraphicsContext& Renderer::GetGraphicsContext()
	{
		return *s_GraphicsContext;
	}

	void Renderer::SetAPI(const API& api)
	{
		s_API = api;

		switch (s_API)
		{
		case API::None:
			s_GraphicsContext = nullptr;
			s_RendererAPI     = nullptr;
			break;
		case API::Vulkan:
			s_GraphicsContext = std::make_unique<VulkanContext>();
			s_RendererAPI     = std::make_unique<VulkanRendererAPI>();
		}
	}

	void Renderer::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
	{
		s_RendererAPI->SetViewport(x, y, width, height);
	}

	void Renderer::WaitIdle()
	{
		s_RendererAPI->WaitIdle();
	}

	void Renderer::FramebufferResized()
	{
		s_RendererAPI->FramebufferResized();
	}

	void Renderer::BeginRenderPass()
	{
		s_RendererAPI->BeginRenderPass();
	}

	void Renderer::EndRenderPass()
	{
		s_RendererAPI->EndRenderPass();
	}

	void Renderer::DrawQuad()
	{
		s_RendererAPI->Draw(s_RendererData.QuadVertexBuffer, s_RendererData.QuadIndexBuffer);
	}
}
