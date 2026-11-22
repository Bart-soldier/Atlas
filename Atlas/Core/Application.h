#pragma once

#include "Atlas/atlaspch.h"

#include "Atlas/Core/Base.h"

#include "Atlas/Core/Window.h"
#include "Atlas/Events/ApplicationEvent.h"
#include "Atlas/Renderer/Renderer.h"
#include "Atlas/Renderer/ImGuiLayer.h"

int main(int argc, char** argv);

namespace Atlas
{
	struct ApplicationCommandLineArgs
	{
		int Count = 0;
		char** Args = nullptr;

		const char* operator[](int index) const
		{
			return Args[index];
		}
	};

	struct ApplicationSpecification
	{
		std::string Name = "Atlas Application";
		Renderer::API RendererAPI = Renderer::API::Vulkan;
		ApplicationCommandLineArgs CommandLineArgs;
	};

	class Application
	{
	public:
		Application(const ApplicationSpecification& specification);
		virtual ~Application();

		void OnEvent(Event& e);

		Window& GetWindow() { return *m_Window; }

		void Close();

		static Application& Get() { return *s_Instance; }

		const ApplicationSpecification& GetSpecification() const { return m_Specification; }

		virtual void OnImGuiRender() {}

	private:
		void Run();

		bool OnWindowClose (WindowCloseEvent & e);
		bool OnWindowResize(WindowResizeEvent& e);

		ApplicationSpecification  m_Specification;
		std::unique_ptr<Window>   m_Window;
		std::unique_ptr<Renderer> m_Renderer;
		std::unique_ptr<ImGuiLayer> m_ImGuiLayer;
		bool m_Running   = true;
		bool m_Minimized = false;

		static Application* s_Instance;
		friend int ::main(int argc, char** argv);
	};

	// To be defined in CLIENT
	Application* CreateApplication();
	Application* CreateApplication(ApplicationCommandLineArgs args);
}