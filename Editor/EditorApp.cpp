#include <Atlas/Core/EntryPoint.h>

namespace Atlas
{
	class AtlasEditor : public Application
	{
	public:
		AtlasEditor(const ApplicationSpecification& spec)
			: Application(spec)
		{
		}

		~AtlasEditor()
		{
		}
	};

	Application* CreateApplication(ApplicationCommandLineArgs args)
	{
		ApplicationSpecification spec;
		spec.Name = "Atlas Editor";
		spec.CommandLineArgs = args;

		return new AtlasEditor(spec);
	}
}