#pragma once

#include "Atlas/Core/Layer.h"

namespace Atlas
{
	class EditorLayer : public Layer
	{
	public:
		EditorLayer();
		virtual ~EditorLayer() = default;

		virtual void OnAttach() override;
		virtual void OnDetach() override;

		        void OnUpdate     (Timestep timestep) override;
		virtual void OnImGuiRender()                  override;
		        void OnEvent      (Event& event)      override;

	private:
		//bool OnKeyPressed(KeyPressedEvent& e);
		//bool OnMouseButtonPressed(MouseButtonPressedEvent& e);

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
