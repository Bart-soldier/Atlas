#pragma once

#include "Atlas/src/Core/Base.h"

#include "Atlas/src/Core/Window.h"
#include "Atlas/src/Core/LayerStack.h"
#include "Atlas/src/Core/Timestep.h"

#include "Atlas/src/Events/Event.h"
#include "Atlas/src/Events/ApplicationEvent.h"

#include "Atlas/src/Renderer/Renderer.h"

#include "Atlas/src/ImGui/ImGuiLayer.h"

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
		std::string WorkingDirectory;
		Renderer::API RendererAPI = Renderer::API::Vulkan;
		ApplicationCommandLineArgs CommandLineArgs;
	};

	class Application
	{
	public:
		Application(const ApplicationSpecification& specification);
		virtual ~Application();

		void OnEvent(Event& e);

		void PushLayer  (Layer* layer);
		void PushOverlay(Layer* overlay);

		Window& GetWindow() { return *m_Window; }

		void Pause();
		void Unpause();
		void Close();

		ImGuiLayer* GetImGuiLayer() { return m_ImGuiLayer; }

		static Application& Get() { return *s_Instance; }

		const ApplicationSpecification& GetSpecification() const { return m_Specification; }

	private:
		void Run();

		bool OnWindowClose (WindowCloseEvent & e);
		bool OnWindowResize(WindowResizeEvent& e);

		ApplicationSpecification  m_Specification;

		std::unique_ptr<Window>   m_Window;
		std::unique_ptr<Renderer> m_Renderer;

		LayerStack m_LayerStack;
		ImGuiLayer* m_ImGuiLayer;

		bool  m_Running       = true;
		bool  m_Minimized     = false;
		bool  m_Paused        = false;
		float m_LastFrameTime = 0.0f;

		static Application* s_Instance;
		friend int ::main(int argc, char** argv);
	};

	// To be defined in CLIENT
	Application* CreateApplication();
	Application* CreateApplication(ApplicationCommandLineArgs args);
}