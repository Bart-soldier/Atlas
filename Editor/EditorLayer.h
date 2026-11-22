#pragma once

namespace Atlas
{
	class EditorLayer
	{
	public:
		void OnImGuiRender();

	private:
		void DrawDockspace();
		void DrawSceneWindow();
		void DrawEntitiesWindow();
		void DrawPropertiesWindow();
		void DrawStatsWindow();
		void DrawContentBrowserWindow();
		void DrawSettingsWindow();
		void DrawToolbar();
	};
}
