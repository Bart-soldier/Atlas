#include "Atlas/Core/Application.h"

namespace Atlas
{
	Application* Application::s_Instance = nullptr;

	Application::Application(const ApplicationSpecification& specification)
		: m_Specification(specification)
	{
		s_Instance = this;

		m_Window  = Window::Create(WindowProps(m_Specification.Name));

		m_Renderer = std::make_unique<Renderer>(m_Specification.RendererAPI);
	}

	Application::~Application()
	{
	}

	void Application::Run()
	{
		while (!m_Window->ShouldClose())
		{
			m_Window->OnUpdate();

			m_Renderer->DrawFrame();
		}

		m_Renderer->WaitIdle();
	}
}
