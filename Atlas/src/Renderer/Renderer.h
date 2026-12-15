#pragma once

#include "Atlas/src/Renderer/Camera.h"
#include "Atlas/src/Renderer/EditorCamera.h"
#include "Atlas/src/Renderer/Texture.h"
#include "Atlas/src/Renderer/SubTexture2D.h"
#include "Atlas/src/Renderer/Framebuffer.h"

#include "Atlas/src/Scene/Components.h"

#include <glm/glm.hpp>

namespace Atlas
{
	class GraphicsContext;
	class RendererAPI;

	class Renderer
	{
	public:
		enum class API
		{
			None   = 0,
			Vulkan = 1
		};

		enum class RenderBuffers
		{
			Final = 0,
		};

		Renderer(const API& api);
		~Renderer();

		static API GetAPI() { return s_API; }
		static GraphicsContext& GetGraphicsContext();
		static RendererAPI& GetRendererAPI();

		static void SetAPI(const API& api);

		static bool ResizeFramebuffer(uint32_t width, uint32_t height);

		static       void           SetDisplayedBuffer(RenderBuffers bufferType);
		static const RenderBuffers& GetDisplayedBuffer();
		static       void*          GetDisplayedRenderBufferID();

		static void RequestEntityIDFromPixel(int x, int y, std::function<void(const int32_t&)> callback = nullptr);

		static void WaitIdle();
		static void WindowResized();

		static void BeginGraphicsRenderingPass();
		static void EndGraphicsRenderingPass();
		static void BeginImGuiRenderingPass();
		static void EndImGuiRenderingPass();

		static void BeginScene(const Camera& camera, const TransformComponent& cameraTransform);
		static void BeginScene(const EditorCamera& camera);
		static void EndScene();
		static void NextBatch();

		// Primitives
		static void DrawQuad       (const glm::vec2& position,  const glm::vec2& size,  const glm::vec4& color);
		static void DrawQuad       (const glm::vec3& position,  const glm::vec2& size,  const glm::vec4& color);
		static void DrawRotatedQuad(const glm::vec2& position,  const glm::vec2& size,  const glm::vec4& color, float rotation);
		static void DrawRotatedQuad(const glm::vec3& position,  const glm::vec2& size,  const glm::vec4& color, float rotation);
		static void DrawQuad       (const glm::mat4& transform, const glm::vec4& color, int entityID = -1);

		static void DrawQuad       (const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture,                 float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawQuad       (const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture,                 float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawRotatedQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float rotation, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawRotatedQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture2D>& texture, float rotation, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawQuad       (const glm::mat4& transform, const std::shared_ptr<Texture2D>& texture, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f), int entityID = -1);

		static void DrawQuad       (const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture,                 float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawQuad       (const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture,                 float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawRotatedQuad(const glm::vec2& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float rotation, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawRotatedQuad(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture2D>& subTexture, float rotation, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
		static void DrawQuad       (const glm::mat4& transform, const std::shared_ptr<SubTexture2D>& subTexture, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f), int entityID = -1);


		static void DrawSprite(const glm::mat4& transform, const SpriteRendererComponent& src, int entityID);

		// Stats
		struct Statistics
		{
			uint32_t DrawCalls        = 0;
			uint32_t QuadCount        = 0;
			uint32_t SelectionCount   = 0;
			uint32_t TotalVertexCount = 0;
			uint32_t TotalIndexCount  = 0;
		};
		static void ResetStats();
		static Statistics GetStats();

	private:
		static void Init();
		static void Shutdown();

		static void InitQuadData();
		static void InitUniforms();
		static void InitTextures();
		static void InitFramebuffers();
		static void InitGraphicsPipelines();

		static void SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition);
		static uint32_t EnsureTextureSlot(const std::shared_ptr<Texture2D>& texture);

		static void StartBatch();
		static void Flush();

		static API s_API;

		static std::unique_ptr<GraphicsContext> s_GraphicsContext;
		static std::unique_ptr<RendererAPI>     s_RendererAPI;
	};
}
