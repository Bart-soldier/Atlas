#pragma once

#include "Atlas/src/Renderer/EditorCamera.h"
#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Core/Layer.h"
#include "Atlas/src/Events/ApplicationEvent.h"
#include "Atlas/src/Events/MouseEvent.h"
#include "Atlas/src/Events/KeyEvent.h"

#include "Editor/src/Panels/SceneHierarchyPanel.h"
#include "Editor/src/Panels/SceneSettingsPanel.h"
#include "Editor/src/Panels/ContentBrowserPanel.h"
#include "Editor/src/Utils/ImGuiImage.h"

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

		void NewProject(bool saveCurrentScene = false);
		bool OpenProject();
		void OpenProject(const std::filesystem::path& path);
		void SaveProject();

		std::shared_ptr<Scene> NewScene();
		std::shared_ptr<Scene> NewScene(std::string name);
		std::shared_ptr<Scene> New2DStarterScene();
		void OpenScene();
		void OpenScene(const std::filesystem::path& path);
		void SetEditorScene(std::shared_ptr<Scene> scene);
		void SetEditorScene(std::shared_ptr<Scene> scene, const std::filesystem::path& path);

		void SaveScene();
		void SaveSceneAs();
		void SerializeScene(std::shared_ptr<Scene> scene, const std::filesystem::path& path);

		// Events
		bool OnWindowMoved(WindowMovedEvent& e) { m_ViewportInvalidated = true; return false; }

		// Toolbar Buttons
		void OnScenePlay();
		void OnSceneStop();

		// UI Panels
		void UI_Toolbar();

		// Viewport related
		EditorCamera m_EditorCamera;
		glm::vec2    m_ViewportMousePosition = { 0.0f, 0.0f };
		glm::vec2    m_ViewportSize          = { 0.0f, 0.0f };
		glm::vec2    m_ViewportBounds[2]     = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };
		bool         m_ViewportFocused       = false;
		bool         m_ViewportHovered       = false;
		bool         m_ViewportInvalidated   = false;
		int          m_GizmoType             = -1;

		// For synchronisation purposes
		std::vector<std::function<void()>> m_DeferredOperations;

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
		SceneSettingsPanel  m_SceneSettingsPanel;
		std::unique_ptr<ContentBrowserPanel> m_ContentBrowserPanel;

		// Editor resources
		std::shared_ptr<ImGuiImage> m_IconPlay;
		std::shared_ptr<ImGuiImage> m_IconStop;
	};
}
