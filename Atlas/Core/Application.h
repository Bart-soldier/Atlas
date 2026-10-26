#pragma once

#include "Atlas/atlaspch.h"

#include "Atlas/Core/Window.h"
#include "Atlas/Renderer/Renderer.h"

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

		Window& GetWindow() { return *m_Window; }

		static Application& Get() { return *s_Instance; }

		const ApplicationSpecification& GetSpecification() const { return m_Specification; }

	private:
		void Run();

		ApplicationSpecification m_Specification;
		std::unique_ptr<Window> m_Window;

		std::unique_ptr<Renderer> m_Renderer;

		static Application* s_Instance;
		friend int ::main(int argc, char** argv);
	};

	// To be defined in CLIENT
	Application* CreateApplication();
	Application* CreateApplication(ApplicationCommandLineArgs args);
}