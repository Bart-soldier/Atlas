#include "Atlas/atlaspch.h"

#include "Atlas/Renderer/Renderer.h"

#include "Atlas/Core/Application.h"
#include "Atlas/Core/Window.h"

#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Renderer/Buffer.h"
#include "Atlas/Renderer/UniformBuffer.h"
#include "Atlas/Renderer/Shader.h"
#include "Atlas/Renderer/GraphicsPipeline.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Atlas
{
	struct SimpleVertex
	{
		glm::vec3 Position;
		glm::vec4 Color;

		// Editor-only
		int EntityID;
	};

	// 2D
	struct QuadVertex
	{
		glm::vec3 Position;
		glm::vec4 Color;
		glm::vec2 TexCoord;
		uint32_t  TexIndex;
		float     TilingFactor;

		// Editor-only
		int EntityID;

		static vk::VertexInputBindingDescription GetBindingDescription()
		{
			return
			{
				.binding = 0,
				.stride = sizeof(QuadVertex),
				.inputRate = vk::VertexInputRate::eVertex
			};
		}

		static std::array<vk::VertexInputAttributeDescription, 6> GetAttributeDescriptions()
		{
			return
			{
				{
					{
						.location = 0,
						.binding = 0,
						.format = vk::Format::eR32G32B32Sfloat,
						.offset = offsetof(QuadVertex, Position)
					 },
					 {
						 .location = 1,
						 .binding = 0,
						 .format = vk::Format::eR32G32B32A32Sfloat,
						 .offset = offsetof(QuadVertex, Color)
					 },
					 {
						.location = 2,
						.binding = 0,
						.format = vk::Format::eR32G32Sfloat,
						.offset = offsetof(QuadVertex, TexCoord)
					 },
					 {
						.location = 3,
						.binding = 0,
						.format = vk::Format::eR32Uint,
						.offset = offsetof(QuadVertex, TexIndex)
					 },
					 {
						.location = 4,
						.binding = 0,
						.format = vk::Format::eR32Sfloat,
						.offset = offsetof(QuadVertex, TilingFactor)
					 },
					 {
						.location = 5,
						.binding = 0,
						.format = vk::Format::eR32Sint,
						.offset = offsetof(QuadVertex, EntityID)
					 },
				}
			};
		}
	};

	struct RendererData
	{
		// Per draw call
		static const uint32_t MaxTriangles    = 200000;
		static const uint32_t MaxVertices     = MaxTriangles * 3; // TODO: Check renderer capabilities
		static const uint32_t MaxIndices      = MaxTriangles * 3; // TODO: Check renderer capabilities
		static const uint32_t MaxQuads        = MaxTriangles / 2;
		static const uint32_t MaxQuadVertices = MaxQuads * 4; // TODO: Check renderer capabilities
		static const uint32_t MaxQuadIndices  = MaxQuads * 6; // TODO: Check renderer capabilities
		static const uint32_t MaxTextureSlots = 32; // TODO: Check renderer capabilities

		std::shared_ptr<GraphicsPipeline> SpriteRenderer;

		std::shared_ptr<VertexBuffer> QuadVertexBuffer;
		std::shared_ptr<IndexBuffer>  QuadIndexBuffer;
		std::shared_ptr<Shader>       QuadShader;
		glm::vec4                     QuadVertexPositions[4];
		uint32_t                      QuadVertexCount      = 0;
		uint32_t                      QuadIndexCount       = 0;
		QuadVertex*                   QuadVertexBufferBase = nullptr;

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
		Init2DRenderer();
	}

	void Renderer::Init2DRenderer()
	{
		s_RendererData.QuadShader = Shader::Create(
			std::array{
				ShaderProp{ ShaderStage::Vertex,   "vertMain", std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv" },
				ShaderProp{ ShaderStage::Fragment, "fragMain", std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv" },
			});

		s_RendererData.QuadVertexBuffer = VertexBuffer::Create(s_RendererData.MaxQuadVertices * sizeof(QuadVertex));
		s_RendererData.QuadVertexBuffer->SetLayout({
			{ DataType::Float3, "a_Position"     },
			{ DataType::Float4, "a_Color"        },
			{ DataType::Float2, "a_TexCoord"     },
			{ DataType::UInt,   "a_TexIndex"     },
			{ DataType::Float,  "a_TilingFactor" },
			{ DataType::Int,    "a_EntityID"     }
		});
		s_RendererData.QuadShader->SetLayout(s_RendererData.QuadVertexBuffer->GetLayout(), 0);

		s_RendererData.QuadVertexBufferBase = new QuadVertex[s_RendererData.MaxQuadVertices];

		s_RendererData.QuadVertexPositions[0] = { -0.5f, -0.5f, 0.0f, 1.0f };
		s_RendererData.QuadVertexPositions[1] = {  0.5f, -0.5f, 0.0f, 1.0f };
		s_RendererData.QuadVertexPositions[2] = {  0.5f,  0.5f, 0.0f, 1.0f };
		s_RendererData.QuadVertexPositions[3] = { -0.5f,  0.5f, 0.0f, 1.0f };

		// Quad IBO / EBO
		uint32_t* quadIndices = new uint32_t[s_RendererData.MaxQuadIndices];
		uint32_t offset = 0;
		for (uint32_t i = 0; i < s_RendererData.MaxQuadIndices; i += 6)
		{
			quadIndices[i + 0] = offset + 0;
			quadIndices[i + 1] = offset + 1;
			quadIndices[i + 2] = offset + 2;

			quadIndices[i + 3] = offset + 2;
			quadIndices[i + 4] = offset + 3;
			quadIndices[i + 5] = offset + 0;

			offset += 4;
		}

		s_RendererData.QuadIndexBuffer  = IndexBuffer ::Create(quadIndices, s_RendererData.MaxQuadIndices * sizeof(uint32_t));
		delete[] quadIndices;

		s_RendererData.SpriteRenderer = GraphicsPipeline::Create(*s_RendererData.QuadShader);

		// TODO: Move elsewhere
		s_RendererData.CameraUniformBuffer = UniformBuffer::Create(sizeof(RendererData::CameraData), 0);
	}

	void Renderer::Shutdown()
	{
		s_RendererData.CameraUniformBuffer = nullptr;

		s_RendererData.SpriteRenderer = nullptr;

		s_RendererData.QuadShader       = nullptr;
		s_RendererData.QuadIndexBuffer  = nullptr;
		delete[] s_RendererData.QuadVertexBufferBase;
		s_RendererData.QuadVertexBuffer = nullptr;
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

	void Renderer::BeginRenderingPass()
	{
		s_RendererAPI->BeginRenderingPass(*s_RendererData.SpriteRenderer, *s_RendererData.CameraUniformBuffer);
	}

	void Renderer::EndRenderingPass()
	{
		s_RendererAPI->EndRenderingPass();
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

	void Renderer::BeginScene(const Camera& camera, const TransformComponent& cameraTransform/*, const std::vector<LightData>& lights*/)
	{
		SetUniformBuffers(camera.GetProjection(), glm::inverse(cameraTransform.GetTransform()), cameraTransform.Translation);
		//SetStorageBuffers(lights);

		//StartBatch();
	}

	void Renderer::BeginScene(const EditorCamera& camera/*, const std::vector<LightData>& lights*/)
	{
		SetUniformBuffers(camera.GetProjection(), camera.GetViewMatrix(), camera.GetPosition());
		//SetStorageBuffers(lights);

		//StartBatch();
	}

	void Renderer::EndScene()
	{
		//Flush();
	}

	//void Renderer::DrawQuad()
	//{
	//	s_RendererAPI->Draw(s_RendererData.QuadVertexBuffer, s_RendererData.QuadIndexBuffer, s_RendererData.CameraUniformBuffer);
	//}

	void Renderer::SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition)
	{
		s_RendererData.CameraBuffer.ViewProjection = cameraProjection * cameraView;
		s_RendererData.CameraBuffer.Projection     = cameraProjection;
		s_RendererData.CameraBuffer.View           = cameraView;
		s_RendererData.CameraBuffer.Position       = glm::vec4(cameraPosition, 0.0f);
		s_RendererData.CameraUniformBuffer->SetData(&s_RendererData.CameraBuffer, sizeof(RendererData::CameraData));
	}


	void Renderer::DrawQuad(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color)
	{
		DrawQuad({ position.x, position.y, 0.0f }, size, color);
	}

	void Renderer::DrawQuad(const glm::vec3& position, const glm::vec2& size, const glm::vec4& color)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, color);
	}

	void Renderer::DrawRotatedQuad(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color, float rotation)
	{
		DrawRotatedQuad({ position.x, position.y, 0.0f }, size, color, rotation);
	}

	void Renderer::DrawRotatedQuad(const glm::vec3& position, const glm::vec2& size, const glm::vec4& color, float rotation)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::rotate(glm::mat4(1.0f), rotation, { 0.0f, 0.0f, 1.0f })
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, color);
	}

	void Renderer::DrawQuad(const glm::mat4& transform, const glm::vec4& color, int entityID)
	{
		constexpr size_t    quadVertexCount = 4;
		constexpr size_t    quadIndexCount  = 6;
		const     uint32_t  textureIndex    = 0; // White Texture
		constexpr glm::vec2 textureCoords[] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
		const     float     tilingFactor    = 1.0f;

		for (size_t i = 0; i < quadVertexCount; i++)
		{
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Position     = transform * s_RendererData.QuadVertexPositions[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Color        = color;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexCoord     = textureCoords[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexIndex     = textureIndex;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TilingFactor = tilingFactor;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].EntityID     = entityID;
			s_RendererData.QuadVertexCount++;
		}

		s_RendererData.QuadIndexCount += quadIndexCount;

		s_RendererData.QuadVertexBuffer->SetData(s_RendererData.QuadVertexBufferBase, sizeof(QuadVertex) * s_RendererData.QuadVertexCount);

		s_RendererAPI->Draw(*s_RendererData.QuadVertexBuffer, *s_RendererData.QuadIndexBuffer);

		//RenderCommand::DrawIndexed(s_RendererData.QuadVertexArray, s_RendererData.QuadIndexCount);
	}

	/* --------------- EDITOR-USE VERSION --------------- */

	void Renderer::DrawSprite(const glm::mat4& transform, const SpriteRendererComponent& src, int entityID)
	{
		switch (src.Type)
		{
			case SpriteRendererComponent::RenderType::Square:
				DrawQuad(transform, src.Color, entityID);
				//if (!src.Texture)
				//{
				//	DrawQuad(transform, src.Color, entityID);
				//}
				//else if (src.SubTexture)
				//{
				//	DrawQuad(transform, src.SubTexture, src.TilingFactor, src.Color, entityID);
				//}
				//else
				//{
				//	DrawQuad(transform, src.Texture, src.TilingFactor, src.Color, entityID);
				//}
				break;
			case SpriteRendererComponent::RenderType::Circle:
				//DrawCircle(transform, src.Color, src.Thickness, src.Fade, entityID);
				break;
		}
	}
}
