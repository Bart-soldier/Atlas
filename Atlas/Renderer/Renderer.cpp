#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/Platform/Vulkan/VulkanBuffer.h"

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"

#include <glm/gtc/matrix_transform.hpp>

#include "Atlas/Core/Application.h"
#include "Atlas/Core/Window.h"

namespace Atlas
{
	struct RendererData
	{
		std::shared_ptr<VertexBuffer> QuadVertexBuffer;
		std::shared_ptr<IndexBuffer>  QuadIndexBuffer;

		// Camera
		struct CameraData
		{
			glm::mat4 ViewProjection;
			glm::mat4 Projection;
			glm::mat4 View;
			glm::vec4 Position;
		};
		static_assert(sizeof(CameraData) % 16 == 0);
		CameraData CameraBuffer;
		std::shared_ptr<UniformBuffer> CameraUniformBuffer;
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
		CreateDefaultResources();
	}

	void Renderer::CreateDefaultResources()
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

		s_RendererData.CameraUniformBuffer = UniformBuffer::Create(sizeof(RendererData::CameraData), 0);
	}

	void Renderer::Shutdown()
	{
		s_RendererData.QuadVertexBuffer = nullptr;
		s_RendererData.QuadIndexBuffer  = nullptr;

		s_RendererData.CameraUniformBuffer = nullptr;
	}

	GraphicsContext& Renderer::GetGraphicsContext()
	{
		return *s_GraphicsContext;
	}

	RendererAPI& Renderer::GetRendererAPI()
	{
		return *s_RendererAPI;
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
		UpdateCamera();
	}

	void Renderer::UpdateCamera()
	{
		// TEMP: TODO: REMOVE
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto  currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float>(currentTime - startTime).count();

		auto& window = Application::Get().GetWindow();

		s_RendererData.CameraBuffer.Projection     = glm::perspective(glm::radians(45.0f), static_cast<float>(window.GetWidth()) / static_cast<float>(window.GetHeight()), 0.1f, 10.0f);
		s_RendererData.CameraBuffer.View           = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		s_RendererData.CameraBuffer.ViewProjection = rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		//s_RendererData.CameraBuffer.ViewProjection = s_RendererData.CameraBuffer.Projection * s_RendererData.CameraBuffer.View;
		s_RendererData.CameraBuffer.Position       = glm::vec4(0.0f);
		s_RendererData.CameraUniformBuffer->SetData(&s_RendererData.CameraBuffer, sizeof(RendererData::CameraData));

	}

	void Renderer::EndRenderPass()
	{
		s_RendererAPI->EndRenderPass();
	}

	void Renderer::EndSceneRenderPass()
	{
		s_RendererAPI->EndSceneRenderPass();
	}

	void Renderer::BeginImGuiRenderPass()
	{
		s_RendererAPI->BeginImGuiRenderPass();
	}

	void* Renderer::GetViewportTexture()
	{
		return s_RendererAPI->GetViewportTexture();
	}

	void* Renderer::GetViewportImageView()
	{
		return s_RendererAPI->GetViewportImageView();
	}

	void Renderer::SetViewportTexture(void* texture)
	{
		s_RendererAPI->SetViewportTexture(texture);
	}

	void Renderer::DrawQuad()
	{
		s_RendererAPI->Draw(s_RendererData.QuadVertexBuffer, s_RendererData.QuadIndexBuffer, s_RendererData.CameraUniformBuffer);
	}

	void Renderer::SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition)
	{
		s_RendererData.CameraBuffer.ViewProjection = cameraProjection * cameraView;
		s_RendererData.CameraBuffer.Projection     = cameraProjection;
		s_RendererData.CameraBuffer.View           = cameraView;
		s_RendererData.CameraBuffer.Position       = glm::vec4(cameraPosition, 0.0f);
		s_RendererData.CameraUniformBuffer->SetData(&s_RendererData.CameraBuffer, sizeof(RendererData::CameraData));
	}
}
