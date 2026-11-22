#pragma once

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

		static void BeginRenderPass();
		static void EndSceneRenderPass();
		static void BeginImGuiRenderPass();
		static void EndRenderPass();
		static void* GetViewportTexture();
		static void* GetViewportImageView();
		static void SetViewportTexture(void* texture);

		static void DrawQuad();

	private:
		static void Init();
		static void Shutdown();

		static void CreateDefaultResources();
		static void UpdateCamera();

		static void SetUniformBuffers(const glm::mat4& cameraProjection, const glm::mat4& cameraView, const glm::vec3& cameraPosition);

		static API s_API;

		static std::unique_ptr<GraphicsContext> s_GraphicsContext;
		static std::unique_ptr<RendererAPI>     s_RendererAPI;
	};
}
