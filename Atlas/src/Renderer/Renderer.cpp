#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/Core/Application.h"
#include "Atlas/src/Core/Window.h"

#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/src/Renderer/Buffer.h"
#include "Atlas/src/Renderer/UniformBuffer.h"
#include "Atlas/src/Renderer/Shader.h"
#include "Atlas/src/Renderer/GraphicsPipeline.h"
#include "Atlas/src/Renderer/Descriptor.h"
#include "Atlas/src/Renderer/Framebuffer.h"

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
	};

	struct RendererData
	{
		// Per draw call
		// // TODO: Check renderer capabilities
		static constexpr uint32_t MaxTriangles    = 200000;
		static constexpr uint32_t MaxVertices     = MaxTriangles * 3;
		static constexpr uint32_t MaxIndices      = MaxTriangles * 3;
		static constexpr uint32_t MaxQuads        = MaxTriangles / 2;
		static constexpr uint32_t MaxQuadVertices = MaxQuads * 4;
		static constexpr uint32_t MaxQuadIndices  = MaxQuads * 6;
		static constexpr uint32_t MaxTextureSlots = 32;

		std::shared_ptr<Framebuffer> Framebuffer;
		uint32_t ColorAttachmentIndex;
		uint32_t EntityIDAttachmentIndex;

		std::shared_ptr<GraphicsPipeline> SpriteRenderer;

		std::shared_ptr<VertexBuffer> QuadVertexBuffer;
		std::shared_ptr<IndexBuffer>  QuadIndexBuffer;
		std::shared_ptr<Shader>       QuadShader;
		glm::vec4                     QuadVertexPositions[4];
		uint32_t                      QuadVertexCount      = 0;
		uint32_t                      QuadIndexCount       = 0;
		QuadVertex*                   QuadVertexBufferBase = nullptr;

		// Textures
		std::shared_ptr<Texture2D> WhiteTexture;
		std::array<std::shared_ptr<Texture2D>, MaxTextureSlots> TextureSlots;
		uint32_t TextureSlotIndex = 1; // 0 = white texture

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

		std::shared_ptr<Descriptor> SpriteRendererDescriptors;

		Renderer::RenderBuffers DisplayedRenderBuffer = Renderer::RenderBuffers::Final;

		Renderer::Statistics Stats;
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
		InitQuadData();
		InitUniforms();
		InitTextures();
		InitFramebuffers();
		InitGraphicsPipelines();
	}

	void Renderer::InitQuadData()
	{
		s_RendererData.QuadShader = Shader::Create({
				{ ShaderStage::Vertex,   "vertMain", std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv" },
				{ ShaderStage::Fragment, "fragMain", std::filesystem::path(ATLAS_SHADER_DIR) / "slang.spv" },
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

		s_RendererData.QuadIndexBuffer = IndexBuffer::Create(quadIndices, s_RendererData.MaxQuadIndices * sizeof(uint32_t));
		delete[] quadIndices;
	}

	void Renderer::InitUniforms()
	{
		s_RendererData.CameraUniformBuffer = UniformBuffer::Create(sizeof(RendererData::CameraData), 0);
	}

	void Renderer::InitTextures()
	{
		TextureSpecification whiteTextureSpecification = TextureSpecification();
		whiteTextureSpecification.GenerateMips = false;
		uint32_t whiteTextureData = 0xffffffff;

		s_RendererData.WhiteTexture    = Texture2D::Create(whiteTextureSpecification, 1, &whiteTextureData);
		s_RendererData.TextureSlots[0] = s_RendererData.WhiteTexture;
	}

	void Renderer::InitFramebuffers()
	{
		FramebufferSpecification fbSpec;
		Application& app = Application::Get();
		// TODO: Tie to swap chain?
		// m_FramebufferExtent = vk::Extent2D{ swapChainExtent.width, swapChainExtent.height };
		fbSpec.Width  = app.GetWindow().GetWidth();
		fbSpec.Height = app.GetWindow().GetHeight();

		// Render buffer: Color, EntityID, Depth
		// TODO: Tie to swap chain?
		fbSpec.Attachments = {
			{
				FramebufferTextureFormat::RGBA8,
				{ 0.0f, 0.0f, 0.0f, 1.0f },
				FramebufferUsageBits::SAMPLED,
				false,
				true
			},
			{ 
				FramebufferTextureFormat::RED32I,
				{ -1.0f, 0.0f, 0.0f, 0.0f },
				FramebufferUsageBits::TRANSFER_SRC,
				true
			},
			{ 
				FramebufferTextureFormat::DEPTH32F,
				{1.0f, 0.0f, 0.0f, 0.0f}
			}
		};

		s_RendererData.Framebuffer = Framebuffer::Create(fbSpec);
		s_RendererData.ColorAttachmentIndex    = 0;
		s_RendererData.EntityIDAttachmentIndex = 1;
	}

	void Renderer::InitGraphicsPipelines()
	{
		std::vector<std::shared_ptr<Texture2D>> textures(s_RendererData.TextureSlots.size(), s_RendererData.WhiteTexture);

		s_RendererData.SpriteRendererDescriptors = Descriptor::Create(
			{ s_RendererData.CameraUniformBuffer },
			textures);

		s_RendererData.SpriteRenderer = GraphicsPipeline::Create(*s_RendererData.QuadShader, *s_RendererData.SpriteRendererDescriptors);
	}

	void Renderer::Shutdown()
	{
		s_RendererData.WhiteTexture = nullptr;
		for (auto& texture : s_RendererData.TextureSlots)
		{
			texture = nullptr;
		}

		s_RendererData.CameraUniformBuffer       = nullptr;
		s_RendererData.SpriteRendererDescriptors = nullptr;

		s_RendererData.Framebuffer    = nullptr;
		s_RendererData.SpriteRenderer = nullptr;

		s_RendererData.QuadIndexBuffer  = nullptr;
		delete[] s_RendererData.QuadVertexBufferBase;
		s_RendererData.QuadVertexBuffer = nullptr;
		s_RendererData.QuadShader       = nullptr;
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

	bool Renderer::ResizeFramebuffer(uint32_t width, uint32_t height)
	{
		bool resized = false;
		FramebufferSpecification spec = s_RendererData.Framebuffer->GetSpecification();

		// Zero sized framebuffer is invalid
		if (width > 0.0f && height > 0.0f && (spec.Width != width || spec.Height != height))
		{
			s_RendererData.Framebuffer->Resize(width, height);
			resized = true;
		}

		return resized;
	}

	void Renderer::WaitIdle()
	{
		s_RendererAPI->WaitIdle();
	}

	void Renderer::WindowResized()
	{
		s_RendererAPI->WindowResized();
	}

	void Renderer::BeginGraphicsRenderingPass()
	{
		s_RendererAPI->BeginGraphicsRenderingPass();
		s_RendererData.Framebuffer->EnableAllAttachments();
		s_RendererAPI->BindGraphicsPipeline(
			*s_RendererData.SpriteRenderer,
			*s_RendererData.SpriteRendererDescriptors,
			 s_RendererData.Framebuffer->GetSpecification().Width,
			 s_RendererData.Framebuffer->GetSpecification().Height
		);
	}

	void Renderer::EndGraphicsRenderingPass()
	{
		s_RendererAPI->EndGraphicsRenderingPass();
		s_RendererData.Framebuffer->DisableAllAttachments();
	}

	void Renderer::BeginImGuiRenderingPass()
	{
		s_RendererAPI->BeginImGuiRenderingPass();
	}

	void Renderer::EndImGuiRenderingPass()
	{
		s_RendererAPI->EndImGuiRenderingPass();
	}

	void Renderer::SetDisplayedBuffer(RenderBuffers bufferType)
	{
		s_RendererData.DisplayedRenderBuffer = bufferType;
	}

	const Renderer::RenderBuffers& Renderer::GetDisplayedBuffer()
	{
		return s_RendererData.DisplayedRenderBuffer;
	}

	void* Renderer::GetDisplayedRenderBufferID()
	{
		if (s_RendererData.DisplayedRenderBuffer == RenderBuffers::Final)
		{
			return s_RendererData.Framebuffer->GetColorAttachmentRendererID(s_RendererData.ColorAttachmentIndex);
		}

		ATLAS_CORE_ERROR("Render buffer not available!");
		return nullptr;
	}

	void Renderer::RequestEntityIDFromPixel(int x, int y, std::function<void(const int32_t&)> callback)
	{
		// Translate callback
		s_RendererData.Framebuffer->RequestPixelRead(
			s_RendererData.EntityIDAttachmentIndex,
			x,
			y,
			[redirectedCallback = std::move(callback)](const Framebuffer::PixelValue& pixel)
			{
				if (!redirectedCallback)
				{
					return;
				}

				if (const int32_t* entityID = std::get_if<int32_t>(&pixel))
				{
					redirectedCallback(*entityID);
				}
			}
		);
	}

	void Renderer::ResetStats()
	{
		memset(&s_RendererData.Stats, 0, sizeof(Statistics));
	}

	Renderer::Statistics Renderer::GetStats()
	{
		return s_RendererData.Stats;
	}

	void Renderer::BeginScene(const Camera& camera, const TransformComponent& cameraTransform)
	{
		SetUniformBuffers(camera.GetProjection(), glm::inverse(cameraTransform.GetTransform()), cameraTransform.Translation);

		StartBatch();
	}

	void Renderer::BeginScene(const EditorCamera& camera)
	{
		SetUniformBuffers(camera.GetProjection(), camera.GetViewMatrix(), camera.GetPosition());

		StartBatch();
	}

	void Renderer::EndScene()
	{
		Flush();
	}

	void Renderer::Flush()
	{
		if (s_RendererData.QuadIndexCount)
		{
			// VBO
			s_RendererData.QuadVertexBuffer->SetData(s_RendererData.QuadVertexBufferBase, sizeof(QuadVertex) * s_RendererData.QuadVertexCount);

			s_RendererAPI->DrawIndexed(*s_RendererData.QuadVertexBuffer, *s_RendererData.QuadIndexBuffer, s_RendererData.QuadIndexCount);
			s_RendererData.Stats.DrawCalls++;
		}
	}

	void Renderer::StartBatch()
	{
		s_RendererData.QuadVertexCount = 0;
		s_RendererData.QuadIndexCount  = 0;

		s_RendererData.TextureSlotIndex = 1;
	}

	void Renderer::NextBatch()
	{
		Flush();
		StartBatch();
	}

	void Renderer::SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition)
	{
		s_RendererData.CameraBuffer.ViewProjection = cameraProjection * cameraView;
		s_RendererData.CameraBuffer.Projection     = cameraProjection;
		s_RendererData.CameraBuffer.View           = cameraView;
		s_RendererData.CameraBuffer.Position       = glm::vec4(cameraPosition, 0.0f);
		s_RendererData.CameraUniformBuffer->SetData(&s_RendererData.CameraBuffer, sizeof(RendererData::CameraData));
	}

	uint32_t Renderer::EnsureTextureSlot(const std::shared_ptr<Texture2D>& texture)
	{
		uint32_t textureIndex = 0;

		if (texture == nullptr)
		{
			return textureIndex;
		}

		// Check if texture is already slotted
		for (uint32_t i = 1; i < s_RendererData.TextureSlotIndex; i++)
		{
			if (*s_RendererData.TextureSlots[i] == *texture)
			{
				textureIndex = i;
				break;
			}
		}

		// If texture is not found
		if (textureIndex == 0)
		{
			if (s_RendererData.TextureSlotIndex >= RendererData::MaxTextureSlots)
			{
				NextBatch();
			}

			const auto& vkRendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
			const uint32_t frameIndex = vkRendererAPI.GetFrameIndex();

			textureIndex = s_RendererData.TextureSlotIndex;
			s_RendererData.TextureSlots[s_RendererData.TextureSlotIndex] = texture;
			s_RendererData.SpriteRendererDescriptors->UpdateTextureSlot(frameIndex, textureIndex, texture);

			s_RendererData.TextureSlotIndex++;
		}

		return textureIndex;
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

		if (s_RendererData.QuadVertexCount + quadVertexCount >= RendererData::MaxQuadVertices ||
			s_RendererData.QuadIndexCount  + quadIndexCount  >= RendererData::MaxQuadIndices)
		{
			NextBatch();
		}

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

		s_RendererData.Stats.QuadCount++;
		s_RendererData.Stats.TotalVertexCount += quadVertexCount;
		s_RendererData.Stats.TotalIndexCount  += quadIndexCount;
	}

	/* --------------- TEXTURE VERSION --------------- */

	void Renderer::DrawQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float tilingFactor, const glm::vec4& tintColor)
	{
		DrawQuad({ position.x, position.y, 0.0f }, size, texture, tilingFactor, tintColor);
	}

	void Renderer::DrawQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float tilingFactor, const glm::vec4& tintColor)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, texture, tilingFactor, tintColor);
	}

	void Renderer::DrawRotatedQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float rotation, float tilingFactor, const glm::vec4& tintColor)
	{
		DrawRotatedQuad({ position.x, position.y, 0.0f }, size, texture, rotation, tilingFactor, tintColor);
	}

	void Renderer::DrawRotatedQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float rotation, float tilingFactor, const glm::vec4& tintColor)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::rotate(glm::mat4(1.0f), rotation, { 0.0f, 0.0f, 1.0f })
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, texture, tilingFactor, tintColor);
	}

	void Renderer::DrawQuad(const glm::mat4& transform, const std::shared_ptr<Texture2D>& texture, float tilingFactor, const glm::vec4& tintColor, int entityID)
	{
		constexpr size_t quadVertexCount = 4;
		constexpr size_t quadIndexCount  = 6;
		constexpr glm::vec2 textureCoords[] = {
			{ 0.0f, 0.0f },
			{ 1.0f, 0.0f },
			{ 1.0f, 1.0f },
			{ 0.0f, 1.0f }
		};

		if (s_RendererData.QuadVertexCount + quadVertexCount >= RendererData::MaxQuadVertices ||
			s_RendererData.QuadIndexCount  + quadIndexCount  >= RendererData::MaxQuadIndices)
		{
			NextBatch();
		}

		uint32_t textureIndex = EnsureTextureSlot(texture);

		for (size_t i = 0; i < quadVertexCount; i++)
		{
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Position     = transform * s_RendererData.QuadVertexPositions[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Color        = tintColor;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexCoord     = textureCoords[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexIndex     = textureIndex;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TilingFactor = tilingFactor;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].EntityID     = entityID;
			s_RendererData.QuadVertexCount++;
		}

		s_RendererData.QuadIndexCount += quadIndexCount;

		s_RendererData.Stats.QuadCount++;
		s_RendererData.Stats.TotalVertexCount += quadVertexCount;
		s_RendererData.Stats.TotalIndexCount  += quadIndexCount;
	}

	/* --------------- SUBTEXTURE VERSION --------------- */

	void Renderer::DrawQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float tilingFactor, const glm::vec4& tintColor)
	{
		DrawQuad({ position.x, position.y, 0.0f }, size, subTexture, tilingFactor, tintColor);
	}

	void Renderer::DrawQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float tilingFactor, const glm::vec4& tintColor)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, subTexture, tilingFactor, tintColor);
	}

	void Renderer::DrawRotatedQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float rotation, float tilingFactor, const glm::vec4& tintColor)
	{
		DrawRotatedQuad({ position.x, position.y, 0.0f }, size, subTexture, rotation, tilingFactor, tintColor);
	}

	void Renderer::DrawRotatedQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float rotation, float tilingFactor, const glm::vec4& tintColor)
	{
		glm::mat4 transform =
			  glm::translate(glm::mat4(1.0f), position)
			* glm::rotate(glm::mat4(1.0f), rotation, { 0.0f, 0.0f, 1.0f })
			* glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

		DrawQuad(transform, subTexture, tilingFactor, tintColor);
	}

	void Renderer::DrawQuad(const glm::mat4& transform, const std::shared_ptr<SubTexture2D>& subTexture, float tilingFactor, const glm::vec4& tintColor, int entityID)
	{
		constexpr size_t quadVertexCount = 4;
		constexpr size_t quadIndexCount  = 6;
		const glm::vec2* textureCoords           = subTexture->GetTexCoords();
		const std::shared_ptr<Texture2D> texture = subTexture->GetTexture();

		if (s_RendererData.QuadVertexCount + quadVertexCount >= RendererData::MaxQuadVertices ||
			s_RendererData.QuadIndexCount  + quadIndexCount  >= RendererData::MaxQuadIndices)
		{
			NextBatch();
		}

		uint32_t textureIndex = EnsureTextureSlot(texture);

		for (size_t i = 0; i < quadVertexCount; i++)
		{
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Position     = transform * s_RendererData.QuadVertexPositions[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].Color        = tintColor;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexCoord     = textureCoords[i];
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TexIndex     = textureIndex;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].TilingFactor = tilingFactor;
			s_RendererData.QuadVertexBufferBase[s_RendererData.QuadVertexCount].EntityID     = entityID;
			s_RendererData.QuadVertexCount++;
		}

		s_RendererData.QuadIndexCount += quadIndexCount;

		s_RendererData.Stats.QuadCount++;
		s_RendererData.Stats.TotalVertexCount += quadVertexCount;
		s_RendererData.Stats.TotalIndexCount  += quadIndexCount;
	}

	/* --------------- EDITOR-USE VERSION --------------- */

	void Renderer::DrawSprite(const glm::mat4& transform, const SpriteRendererComponent& src, int entityID)
	{
		switch (src.Type)
		{
			case SpriteRendererComponent::RenderType::Square:
				if (!src.Texture)
				{
					DrawQuad(transform, src.Color, entityID);
				}
				else if (src.SubTexture)
				{
					DrawQuad(transform, src.SubTexture, src.TilingFactor, src.Color, entityID);
				}
				else
				{
					DrawQuad(transform, src.Texture, src.TilingFactor, src.Color, entityID);
				}
				break;
			case SpriteRendererComponent::RenderType::Circle:
				//DrawCircle(transform, src.Color, src.Thickness, src.Fade, entityID);
				break;
		}
	}
}
