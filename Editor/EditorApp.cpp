#include <Atlas/Core/EntryPoint.h>
#include "EditorLayer.h"

namespace Atlas
{
	class AtlasEditor : public Application
	{
	public:
		AtlasEditor(const ApplicationSpecification& spec)
			: Application(spec)
		{
		}

		void OnImGuiRender() override { m_EditorLayer.OnImGuiRender(); }

	private:
		EditorLayer m_EditorLayer;

		~AtlasEditor()
		{
		}
	};

	Application* CreateApplication(ApplicationCommandLineArgs args)
	{
		ApplicationSpecification spec;
		spec.Name = "Atlas Editor";
		spec.RendererAPI = Renderer::API::Vulkan;
		spec.CommandLineArgs = args;

		return new AtlasEditor(spec);
	}
}