#include "Atlas/Core/Application.h"

namespace Atlas
{
	Application* Application::s_Instance = nullptr;

	Application::Application(const ApplicationSpecification& specification)
		: m_Specification(specification)
	{
		s_Instance = this;

		m_Window  = Window::Create(WindowProps(m_Specification.Name));

		m_Context = GraphicsContext::Create();
		m_Context->Init();

		RenderCommand::Init();
	}

	Application::~Application()
	{
	}

	void Application::Run()
	{
		while (!m_Window->ShouldClose())
		{
			m_Window->OnUpdate();
			//DrawFrame();
		}

		//m_device.waitIdle();
	}
}
