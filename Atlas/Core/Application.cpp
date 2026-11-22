#include "Atlas/Core/Application.h"

namespace Atlas
{
	Application* Application::s_Instance = nullptr;

	Application::Application(const ApplicationSpecification& specification)
		: m_Specification(specification)
	{
		s_Instance = this;

		m_Window  = Window::Create(WindowProps(m_Specification.Name));
		m_Window->SetEventCallback(ATLAS_BIND_EVENT_FN(Application::OnEvent));

		m_Renderer = std::make_unique<Renderer>(m_Specification.RendererAPI);
		m_ImGuiLayer = ImGuiLayer::Create();
	}

	Application::~Application()
	{
	}

	void Application::Run()
	{
		while (m_Running)
		{
			if (!m_Minimized)
			{
				m_ImGuiLayer->Begin();
				m_Renderer->BeginRenderPass();
				m_Renderer->DrawQuad();
				m_Renderer->EndSceneRenderPass();
				m_Renderer->BeginImGuiRenderPass();
				OnImGuiRender();
				m_ImGuiLayer->End();
				m_Renderer->EndRenderPass();
			}

			m_Window->OnUpdate();
		}

		m_Renderer->WaitIdle();
	}

	void Application::Close()
	{
		m_Running = false;
	}

	void Application::OnEvent(Event& e)
	{
		EventDispatcher dispatcher(e);
		dispatcher.Dispatch<WindowCloseEvent> (ATLAS_BIND_EVENT_FN(Application::OnWindowClose));
		dispatcher.Dispatch<WindowResizeEvent>(ATLAS_BIND_EVENT_FN(Application::OnWindowResize));
	}

	bool Application::OnWindowClose(WindowCloseEvent& e)
	{
		m_Running = false;
		return true;
	}

	bool Application::OnWindowResize(WindowResizeEvent& e)
	{
		m_Renderer->FramebufferResized();

		if (e.GetWidth() == 0 || e.GetHeight() == 0)
		{
			m_Minimized = true;
			return false;
		}

		m_Minimized = false;

		return false;
	}
}
