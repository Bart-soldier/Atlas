#pragma once

#include "Atlas/Renderer/EditorCamera.h"
#include "Atlas/Scene/Entity.h"
#include "Atlas/Core/Layer.h"
#include "Atlas/Events/ApplicationEvent.h"
#include "Atlas/Events/MouseEvent.h"
#include "Atlas/Events/KeyEvent.h"

#include "Editor/Panels/SceneHierarchyPanel.h"
#include "Editor/Utils/ImGuiImage.h"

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
		bool OnKeyPressed(KeyPressedEvent& e);
		bool OnMouseButtonPressed(MouseButtonPressedEvent& e);

		bool IsViewportClickable();

		void OnDuplicateEntity();
		void OnDestroyEntity();

		std::shared_ptr<Scene> NewScene();
		std::shared_ptr<Scene> NewScene(std::string name);
		std::shared_ptr<Scene> New2DStarterScene();

		void SetEditorScene(std::shared_ptr<Scene> scene);
		void SetEditorScene(std::shared_ptr<Scene> scene, const std::filesystem::path& path);

		// Events
		bool OnWindowMoved(WindowMovedEvent& e) { m_ViewportInvalidated = true; return false; }

		// Toolbar Buttons
		void OnScenePlay();
		void OnSceneStop();

		// UI Panels
		void UI_Toolbar();

		// Viewport related
		EditorCamera m_EditorCamera;
		glm::vec2    m_ViewportSize        = { 0.0f, 0.0f };
		glm::vec2    m_ViewportBounds[2]   = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };
		bool         m_ViewportFocused     = false;
		bool         m_ViewportHovered     = false;
		bool         m_ViewportInvalidated = false;
		Entity*      m_HoveredEntity       = nullptr;
		int          m_GizmoType           = -1;

		enum class SceneState
		{
			Edit = 0, Play = 1
		};
		SceneState m_SceneState = SceneState::Edit;

		std::shared_ptr<Scene> m_ActiveScene;
		std::shared_ptr<Scene> m_EditorScene;
		std::filesystem::path  m_EditorScenePath;

		// Panels
		SceneHierarchyPanel m_SceneHierarchyPanel;

		// Editor resources
		std::shared_ptr<ImGuiImage> m_IconPlay;
		std::shared_ptr<ImGuiImage> m_IconStop;
	};
}
