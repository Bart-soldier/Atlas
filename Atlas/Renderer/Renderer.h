#pragma once

#include "Atlas/Renderer/Camera.h"
#include "Atlas/Renderer/EditorCamera.h"
#include "Atlas/Renderer/Texture.h"

#include "Atlas/Scene/Components.h"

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

		Renderer(const API& api);
		~Renderer();

		static API GetAPI() { return s_API; }
		static GraphicsContext& GetGraphicsContext();
		static RendererAPI& GetRendererAPI();

		static void SetAPI(const API& api);

		static void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height);

		static void WaitIdle();
		static void FramebufferResized();

		static void BeginRenderingPass();
		static void EndRenderingPass();
		static void BeginEditorRenderingPass();
		static void EndEditorScenePass();
		static void SubmitEditorFrame(bool hasImGuiDrawData);
		static void* GetViewportTexture();
		static void* GetViewportImageView();
		static void SetViewportTexture(void* texture);

		static void BeginScene(const Camera& camera, const TransformComponent& cameraTransform/*, const std::vector<LightData>& lights*/);
		static void BeginScene(const EditorCamera& camera/*, const std::vector<LightData>& lights*/);
		static void EndScene();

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

		static void DrawSprite(const glm::mat4& transform, const SpriteRendererComponent& src, int entityID);

	private:
		static void Init();
		static void Shutdown();

		static void InitQuadData();
		static void InitUniforms();
		static void InitTextures();
		static void InitGraphicsPipelines();

		static void SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition);
		static uint32_t EnsureTextureSlot(const std::shared_ptr<Texture2D>& texture);

		static API s_API;

		static std::unique_ptr<GraphicsContext> s_GraphicsContext;
		static std::unique_ptr<RendererAPI>     s_RendererAPI;
	};
}
