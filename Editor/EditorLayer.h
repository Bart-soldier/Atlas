#pragma once

#include "Atlas/Renderer/EditorCamera.h"
#include "Atlas/Scene/Entity.h"
#include "Atlas/Core/Layer.h"
#include "Atlas/Events/ApplicationEvent.h"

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

		// Events
		bool OnWindowMoved(WindowMovedEvent& e) { m_ViewportInvalidated = true; return false; }

		// Viewport related
		glm::vec2 m_ViewportSize = { 0.0f, 0.0f };
		glm::vec2 m_ViewportBounds[2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };
		bool m_ViewportFocused = false, m_ViewportHovered = false;
		EditorCamera m_EditorCamera;
		int m_GizmoType = -1;
		//Entity* m_HoveredEntity = nullptr;
		bool m_ViewportInvalidated = false;

		enum class SceneState
		{
			Edit = 0, Play = 1
		};
		SceneState m_SceneState = SceneState::Edit;
	};
}
