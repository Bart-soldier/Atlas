#include "Editor/src/EditorLayer.h"

#include "Atlas/src/Core/Application.h"
#include "Atlas/src/Core/Input.h"
#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Utils/PlatformUtils.h"
#include "Atlas/src/Scene/SceneSerializer.h"
#include "Atlas/src/Project/Project.h"
#include "Atlas/src/Math/Math.h"
#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Editor/src/Utils/AssetUtils.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <ImGuizmo.h>

namespace Atlas
{
	EditorLayer::EditorLayer()
		: Layer("EditorLayer")
	{}

	void EditorLayer::OnAttach()
	{
		// Editor resources
		m_IconPlay = ImGuiImage::Create(AssetUtils::ResolveEditorAssetPath("Icons/PlayButton.png"));
		m_IconStop = ImGuiImage::Create(AssetUtils::ResolveEditorAssetPath("Icons/StopButton.png"));

		auto commandLineArgs = Application::Get().GetSpecification().CommandLineArgs;
		if (commandLineArgs.Count > 1)
		{
			OpenProject(commandLineArgs[1]);
		}
		else
		{
			m_ContentBrowserPanel = std::make_unique<ContentBrowserPanel>();
			New2DStarterScene();
			m_EditorCamera = EditorCamera(30.0f, 1.778f, 0.1f, 1000.0f);
		}

		m_DeferredOperations.reserve(10);
		m_SceneHierarchyPanel.SetDeferredOperationCallback([this](std::function<void()> op)
		{
			m_DeferredOperations.push_back(op);
		});
	}

	void EditorLayer::OnDetach()
	{
	}

	void EditorLayer::OnUpdate(Timestep ts)
	{
		if (m_ActiveScene == nullptr)
		{
			return;
		}

		if (!m_DeferredOperations.empty())
		{
			Renderer::WaitIdle();

			for (auto& operation : m_DeferredOperations)
			{
				operation();
			}
			m_DeferredOperations.clear();
		}

		// Resize
		if (Renderer::ResizeFramebuffer((uint32_t)m_ViewportSize.x, (uint32_t)m_ViewportSize.y))
		{
			m_EditorCamera.SetViewportSize(m_ViewportSize.x, m_ViewportSize.y);
			m_ActiveScene->OnViewportResize((uint32_t)m_ViewportSize.x, (uint32_t)m_ViewportSize.y);
			m_ViewportInvalidated = true;
		}

		// Get mouse position
		auto [mx, my] = ImGui::GetMousePos();
		m_ViewportMousePosition.x = (int)(mx - m_ViewportBounds[0].x);
		m_ViewportMousePosition.y = (int)(m_ViewportSize.y - (my - m_ViewportBounds[0].y));
		m_ViewportHovered = m_ViewportMousePosition.x >= 0 && m_ViewportMousePosition.y >= 0 && m_ViewportMousePosition.x < (int)m_ViewportSize.x && m_ViewportMousePosition.y < (int)m_ViewportSize.y;

		// Render
		Renderer::ResetStats();

		Renderer::BeginGraphicsRenderingPass();

		switch (m_SceneState)
		{
			case SceneState::Edit:
			{
				if (m_ViewportHovered)
				{
					m_EditorCamera.OnUpdate(ts);
				}

				if (m_ActiveScene)
				{
					m_ActiveScene->OnUpdateEditor(ts, m_EditorCamera, m_SceneHierarchyPanel.GetSelectedEntity());
				}
				break;
			}
			case SceneState::Play:
			{
				if (m_ActiveScene)
				{
					m_ActiveScene->OnUpdateRuntime(ts);
				}
				break;
			}
		}

		Renderer::EndGraphicsRenderingPass();
	}

	void EditorLayer::OnEvent(Event& e)
	{
		if (m_SceneState == SceneState::Edit && m_ViewportHovered)
		{
			m_EditorCamera.OnEvent(e);
		}

		EventDispatcher dispatcher(e);
		dispatcher.Dispatch<WindowMovedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnWindowMoved));
		dispatcher.Dispatch<KeyPressedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnKeyPressed));
		dispatcher.Dispatch<MouseButtonPressedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnMouseButtonPressed));
	}

	bool EditorLayer::OnKeyPressed(KeyPressedEvent& e)
	{
		// Editor-only shortcuts
		if (e.IsRepeat() || m_SceneState != SceneState::Edit || Application::Get().GetImGuiLayer()->GetActiveWidgetID() != 0)
		{
			return false;
		}

		bool control = Input::IsKeyPressed(Key::LeftControl) || Input::IsKeyPressed(Key::RightControl);
		bool shift   = Input::IsKeyPressed(Key::LeftShift)   || Input::IsKeyPressed(Key::RightShift);

		switch (e.GetKeyCode())
		{
			// Project Commands
			case Key::N:
				if (control)
				{
					NewScene();
				}
				break;
			case Key::O:
				if (control)
				{
					OpenProject();
				}
				break;
			case Key::S:
				if (control)
				{
					if (shift)
					{
						SaveSceneAs();
					}
					else
					{
						SaveScene();
					}
				}
				break;

			// Scene Commands
			case Key::D:
				if (control)
				{
					OnDuplicateEntity();
				}
				break;
			case Key::Delete:
			{
				OnDestroyEntity();
				break;
			}

			// Gizmos
			case Key::Q:
				if (!ImGuizmo::IsUsing())
				{
					m_GizmoType = -1;
				}
				break;
			case Key::T:
				if (!ImGuizmo::IsUsing())
				{
					m_GizmoType = ImGuizmo::OPERATION::TRANSLATE;
				}
				break;
			case Key::R:
				if (!ImGuizmo::IsUsing())
				{
					m_GizmoType = ImGuizmo::OPERATION::ROTATE;
				}
				break;
			case Key::E:
				if (!ImGuizmo::IsUsing())
				{
					m_GizmoType = ImGuizmo::OPERATION::SCALE;
				}
				break;
		}

		return false;
	}

	bool EditorLayer::OnMouseButtonPressed(MouseButtonPressedEvent& e)
	{
		switch (e.GetMouseButton())
		{
			case Mouse::ButtonLeft:
				if (IsViewportClickable())
				{
					Renderer::RequestEntityIDFromPixel(
						m_ViewportMousePosition.x,
						m_ViewportMousePosition.y,
						[this](int32_t entityID)
						{
							Entity* selectedEntity = nullptr;

							if (entityID != -1)
							{
								selectedEntity = m_ActiveScene->GetEntity(static_cast<entt::entity>(entityID));
							}

							m_SceneHierarchyPanel.SelectEntity(selectedEntity);
						}
					);
				}
				break;
			case Mouse::ButtonRight:
				if (IsViewportClickable())
				{
					Renderer::RequestEntityIDFromPixel(
						m_ViewportMousePosition.x,
						m_ViewportMousePosition.y,
						[this](int32_t entityID)
						{
							Entity* selectedEntity = nullptr;

							if (entityID != -1)
							{
								selectedEntity = m_ActiveScene->GetEntity(static_cast<entt::entity>(entityID));
							}

							m_SceneHierarchyPanel.SelectEntity(selectedEntity);
						}
					);
				}
				break;
		}

		return false;
	}

	bool EditorLayer::IsViewportClickable()
	{
		return m_ViewportHovered && !ImGuizmo::IsOver() && !Input::IsKeyPressed(Key::LeftAlt);
	}

	void EditorLayer::OnDuplicateEntity()
	{
		m_SceneHierarchyPanel.DuplicateSelectedEntity();
	}

	void EditorLayer::OnDestroyEntity()
	{
		m_SceneHierarchyPanel.DestroySelectedEntity();
	}

	void EditorLayer::NewProject(bool saveCurrentScene)
	{
		std::filesystem::path path = FileDialogs::SaveFile("Atlas Project\0");
		if (!path.empty())
		{
			std::filesystem::path projectDirectory = path.replace_extension();
			FileHelpers::CreateDirectoryIfNeeded(projectDirectory);
			std::filesystem::path projectSolution  = (path / path.stem()).replace_extension(".atlasproj");

			std::shared_ptr<Project> newProject = Project::New(projectSolution);
			if (!saveCurrentScene || !m_EditorScene)
			{
				New2DStarterScene();
			}

			ScriptEngine::Init(newProject->GetScriptDirectory());

			std::filesystem::path scenePath = newProject->GetAssetDirectory() / "Scenes";
			FileHelpers::CreateDirectoryIfNeeded(scenePath);
			std::string sceneFileName = m_EditorScene->GetName() + ".atlas";
			m_EditorScenePath = scenePath / sceneFileName;
			SaveScene();

			newProject->GetConfig().Name       = path.stem().string();
			newProject->GetConfig().StartScene = m_EditorScenePath;
			SaveProject();

			Application::Get().GetWindow().SetSecondaryTitle(newProject->GetConfig().Name);
			m_ContentBrowserPanel = std::make_unique<ContentBrowserPanel>();
		}
	}

	bool EditorLayer::OpenProject()
	{
		std::string filepath = FileDialogs::OpenFile("Atlas Project (*.atlasproj)\0*.atlasproj\0");
		if (filepath.empty())
		{
			return false;
		}

		OpenProject(filepath);
		return true;
	}

	void EditorLayer::OpenProject(const std::filesystem::path& path)
	{
		if (Project::Load(path))
		{
			ScriptEngine::Init(Project::GetActive()->GetScriptDirectory());

			auto startScenePath = Project::GetAssetFileSystemPath(Project::GetActive()->GetConfig().StartScene);
			OpenScene(startScenePath);

			Application::Get().GetWindow().SetSecondaryTitle(Project::GetActive()->GetConfig().Name);
			m_ContentBrowserPanel = std::make_unique<ContentBrowserPanel>();
		}
	}

	void EditorLayer::SaveProject()
	{
		if (!m_EditorScenePath.empty())
		{
			Project::SaveActive();
		}
		else
		{
			NewProject(true);
		}
	}

	void EditorLayer::OnImGuiRender()
	{
		/*ImGui::ShowDemoWindow();*/

		static bool dockspaceOpen = true;
		static bool opt_fullscreen_persistant = true;
		bool opt_fullscreen = opt_fullscreen_persistant;
		static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

		// We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
		// because it would be confusing to have two docking targets within each others.
		ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		if (opt_fullscreen)
		{
			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos(viewport->Pos);
			ImGui::SetNextWindowSize(viewport->Size);
			ImGui::SetNextWindowViewport(viewport->ID);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
			window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
		}

		// When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background and handle the pass-thru hole, so we ask Begin() to not render a background.
		if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode)
			window_flags |= ImGuiWindowFlags_NoBackground;

		// Important: note that we proceed even if Begin() returns false (aka window is collapsed).
		// This is because we want to keep our DockSpace() active. If a DockSpace() is inactive, 
		// all active windows docked into it will lose their parent and become undocked.
		// We cannot preserve the docking relationship between an active window and an inactive docking, otherwise 
		// any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::Begin("DockSpace Demo", &dockspaceOpen, window_flags);
		ImGui::PopStyleVar();

		if (opt_fullscreen)
			ImGui::PopStyleVar(2);

		// DockSpace
		ImGuiIO& io = ImGui::GetIO();
		ImGuiStyle& style = ImGui::GetStyle();
		float minWinSizeX = style.WindowMinSize.x;
		style.WindowMinSize.x = 370.0f;
		if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
		{
			ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
			ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);
		}

		style.WindowMinSize.x = minWinSizeX;

		if (ImGui::BeginMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				if (ImGui::MenuItem("New Project"))
				{
					NewProject();
				}

				if (ImGui::MenuItem("Open Project...", "Ctrl+O"))
				{
					OpenProject();
				}

				if (ImGui::MenuItem("Save Project"))
				{
					SaveProject();
				}

				ImGui::Separator();

				if (ImGui::MenuItem("New Scene", "Ctrl+N"))
				{
					NewScene();
				}

				if (ImGui::MenuItem("Open Scene"))
				{
					OpenScene();
				}

				if (ImGui::MenuItem("Save Scene", "Ctrl+S"))
				{
					SaveScene();
				}

				if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S"))
				{
					SaveSceneAs();
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Exit"))
				{
					Application::Get().Close();
				}

				ImGui::EndMenu();
			}

			//if (ImGui::BeginMenu("Model"))
			//{
			//	if (ImGui::MenuItem("Load..."))
			//	{
			//		LoadModel();
			//	}

			//	ImGui::EndMenu();
			//}

			ImGui::EndMenuBar();
		}

		m_SceneHierarchyPanel .OnImGuiRender();
		m_SceneSettingsPanel  .OnImGuiRender();
		m_ContentBrowserPanel->OnImGuiRender();

		ImGui::Begin("Renderer Stats");

		ImGui::Text("API: %s", Renderer::GetAPI() == Renderer::API::Vulkan ? "Vulkan" : "None");

		auto stats = Renderer::GetStats();
		ImGui::Text("\nDraw Calls: %d",    stats.DrawCalls);
		ImGui::Text("Quad Count: %d",      stats.QuadCount);
		ImGui::Text("Vertices: %d",        stats.TotalVertexCount);
		ImGui::Text("Indices: %d",         stats.TotalIndexCount);
		ImGui::Text("Selection Count: %d", stats.SelectionCount);

		ImGui::End();

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
		ImGui::Begin("Viewport");

		if (m_ViewportInvalidated)
		{
			auto viewportMinRegion = ImGui::GetWindowContentRegionMin();
			auto viewportMaxRegion = ImGui::GetWindowContentRegionMax();
			auto viewportOffset = ImGui::GetWindowPos();
			m_ViewportBounds[0] = { viewportMinRegion.x + viewportOffset.x, viewportMinRegion.y + viewportOffset.y };
			m_ViewportBounds[1] = { viewportMaxRegion.x + viewportOffset.x, viewportMaxRegion.y + viewportOffset.y };
			m_ViewportInvalidated = false;
		}
		Application::Get().GetImGuiLayer()->BlockEvents(ImGui::IsWindowFocused());

		ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
		m_ViewportSize = { viewportPanelSize.x, viewportPanelSize.y };

		void* viewportTexture = Renderer::GetDisplayedRenderBufferID();

		ImGui::Image(reinterpret_cast<ImTextureID>(viewportTexture), ImVec2{ m_ViewportSize.x, m_ViewportSize.y });

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
			{
				const wchar_t* path = (const wchar_t*)payload->Data;
				OpenScene(path);
			}
			ImGui::EndDragDropTarget();
		}

		// Gizmos
		Entity* selectedEntity = m_SceneHierarchyPanel.GetSelectedEntity();
		if (selectedEntity && m_GizmoType != -1)
		{
			ImGuizmo::SetOrthographic((int)m_EditorCamera.GetProjectionType());
			ImGuizmo::SetDrawlist();

			ImGuizmo::SetRect(m_ViewportBounds[0].x, m_ViewportBounds[0].y, m_ViewportBounds[1].x - m_ViewportBounds[0].x, m_ViewportBounds[1].y - m_ViewportBounds[0].y);

			// Editor camera
			const glm::mat4& cameraProjection = m_EditorCamera.GetProjection();
			glm::mat4 cameraView = m_EditorCamera.GetViewMatrix();

			// Entity transform
			auto& transformComponent = selectedEntity->GetComponent<TransformComponent>();
			glm::mat4 transform = m_ActiveScene->GetEntityTransform(selectedEntity);

			// Snapping
			bool snap = Input::IsKeyPressed(Key::LeftControl);
			float snapValue = 0.5f; // Snap to 0.5m for translation/scale
			// Snap to 45 degrees for rotation
			if (m_GizmoType == ImGuizmo::OPERATION::ROTATE)
			{
				snapValue = 45.0f;
			}

			float snapValues[3] = { snapValue, snapValue, snapValue };

			ImGuizmo::Manipulate(glm::value_ptr(cameraView), glm::value_ptr(cameraProjection),
				(ImGuizmo::OPERATION)m_GizmoType, ImGuizmo::LOCAL, glm::value_ptr(transform),
				nullptr, snap ? snapValues : nullptr);

			if (ImGuizmo::IsUsing())
			{
				glm::vec3 translation, rotation, scale;
				Math::DecomposeTransform(transform, translation, rotation, scale);

				glm::vec3 deltaRotation = rotation - transformComponent.Rotation;
				transformComponent.Translation = translation;
				transformComponent.Rotation += deltaRotation;
				transformComponent.Scale = scale;
			}
		}

		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		if (IsViewportClickable() && ImGui::BeginPopupContextWindow())
		{
			if (ImGui::MenuItem("Duplicate Entity"))
			{
				OnDuplicateEntity();
			}

			if (ImGui::MenuItem("Delete Entity"))
			{
				OnDestroyEntity();
			}

			ImGui::EndPopup();
		}

		ImGui::End();

		UI_Toolbar();

		ImGui::End();
	}

	std::shared_ptr<Scene> EditorLayer::NewScene()
	{
		std::shared_ptr<Scene> newScene = std::make_shared<Scene>();
		SetEditorScene(newScene);
		return newScene;
	}

	std::shared_ptr<Scene> EditorLayer::NewScene(std::string name)
	{
		std::shared_ptr<Scene> newScene = std::make_shared<Scene>(name);
		SetEditorScene(newScene);
		return newScene;
	}

	std::shared_ptr<Scene> EditorLayer::New2DStarterScene()
	{
		std::shared_ptr<Scene> newScene = std::make_shared<Scene>("Starter Scene");
		SetEditorScene(newScene);

		Entity* squareEntity = newScene->CreateEntity("White Square");
		squareEntity->AddComponent<SpriteRendererComponent>();

		Entity* cameraEntity = newScene->CreateEntity("Camera");
		cameraEntity->GetComponent<TransformComponent>().Translation = glm::vec3(0.0f, 0.0f, 10.0f);
		cameraEntity->AddComponent<CameraComponent>();
		CameraComponent* cameraComponent = &cameraEntity->GetComponent<CameraComponent>();
		cameraComponent->Camera.SetProjectionType(Camera::ProjectionType::Perspective);
		
		newScene->SetPrimaryCamera(cameraEntity);

		return newScene;
	}

	void EditorLayer::OpenScene()
	{
		std::filesystem::path path = FileDialogs::OpenFile("Atlas Scene (*.atlas)\0*.atlas\0");
		if (!path.empty())
		{
			OpenScene(path);
		}
	}

	void EditorLayer::OpenScene(const std::filesystem::path& path)
	{
		if (m_SceneState != SceneState::Edit)
		{
			OnSceneStop();
		}

		if (path.extension().string() != ".atlas")
		{
			ATLAS_WARN("Could not load {0} - not a scene file", path.filename().string());
			return;
		}

		std::shared_ptr<Scene> newScene = std::make_shared<Scene>();
		SceneSerializer serializer(newScene);
		if (serializer.Deserialize(path))
		{
			SetEditorScene(newScene, path);
		}
	}

	void EditorLayer::SetEditorScene(std::shared_ptr<Scene> scene)
	{
		SetEditorScene(scene, std::filesystem::path());
	}

	void EditorLayer::SetEditorScene(std::shared_ptr<Scene> scene, const std::filesystem::path& path)
	{
		m_EditorScene = scene;
		m_EditorScene->OnViewportResize((uint32_t)m_ViewportSize.x, (uint32_t)m_ViewportSize.y);
		m_SceneHierarchyPanel.SetContext(m_EditorScene);
		m_SceneSettingsPanel .SetContext(m_EditorScene);

		m_ActiveScene     = m_EditorScene;
		m_EditorScenePath = path;
	}

	void EditorLayer::SaveScene()
	{
		if (!m_EditorScenePath.empty())
		{
			SerializeScene(m_ActiveScene, m_EditorScenePath);
		}
		else
		{
			SaveSceneAs();
		}
	}

	void EditorLayer::SaveSceneAs()
	{
		std::filesystem::path path = FileDialogs::SaveFile("Atlas Scene (*.atlas)\0*.atlas\0");
		if (!path.empty())
		{
			SerializeScene(m_ActiveScene, path);
			m_EditorScenePath = path;
		}
	}

	void EditorLayer::SerializeScene(std::shared_ptr<Scene> scene, const std::filesystem::path& path)
	{
		SceneSerializer serializer(scene);
		serializer.Serialize(path);
	}

	void EditorLayer::OnScenePlay()
	{
		m_SceneState = SceneState::Play;

		m_ActiveScene = Scene::Copy(m_EditorScene);
		if (Project::GetActive() != nullptr && m_ActiveScene->HasScriptsAttached())
		{
			Application::Get().Pause();
			ScriptEngine::Build();
			ScriptEngine::Load();
			ScriptEngine::SetRuntimeScene(m_ActiveScene.get());
			Application::Get().Unpause();
		}

		m_ActiveScene->OnRuntimeStart();

		Entity* selectedEntity = m_SceneHierarchyPanel.GetSelectedEntity();
		UUID selectedEntityUUID = selectedEntity ? selectedEntity->GetUUID() : UUID(0);

		m_SceneHierarchyPanel.SetContext(m_ActiveScene);
		m_SceneHierarchyPanel.SelectEntity(m_ActiveScene->GetEntity(selectedEntityUUID));

		m_SceneSettingsPanel.SetContext(m_ActiveScene);

		ImGui::FocusWindow(ImGui::FindWindowByName("Viewport"));
	}

	void EditorLayer::OnSceneStop()
	{
		m_SceneState = SceneState::Edit;

		if (m_ActiveScene)
		{
			m_ActiveScene->OnRuntimeStop();
		}

		if (Project::GetActive() != nullptr)
		{
			ScriptEngine::SetRuntimeScene(nullptr);
			ScriptEngine::Unload();
		}

		m_ActiveScene = m_EditorScene;

		Entity* selectedEntity = m_SceneHierarchyPanel.GetSelectedEntity();
		UUID selectedEntityUUID = selectedEntity ? selectedEntity->GetUUID() : UUID(0);

		m_SceneHierarchyPanel.SetContext(m_ActiveScene);
		m_SceneHierarchyPanel.SelectEntity(m_ActiveScene->GetEntity(selectedEntityUUID));

		m_SceneSettingsPanel.SetContext(m_ActiveScene);
	}

	void EditorLayer::UI_Toolbar()
	{
		float padding = GImGui->Style.FramePadding.x;

		/* ---------- STYLE ---------- */
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, padding));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(0, 0));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
		auto& colors = ImGui::GetStyle().Colors;
		const auto& buttonHovered = colors[ImGuiCol_ButtonHovered];
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(buttonHovered.x, buttonHovered.y, buttonHovered.z, 0.5f));
		const auto& buttonActive = colors[ImGuiCol_ButtonActive];
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(buttonActive.x, buttonActive.y, buttonActive.z, 0.5f));

		ImGui::Begin("##toolbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

		bool toolbarEnabled = (bool)m_ActiveScene;

		ImVec4 tintColor = ImVec4(1, 1, 1, 1);
		if (!toolbarEnabled)
		{
			tintColor.w = 0.5f;
		}

		/* ---------- POLYGON TYPE ---------- */
		ImGui::PushItemWidth(120);
		ImGui::SetCursorPosX(padding);
		ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.5 - ImGui::GetTextLineHeightWithSpacing() * 0.5);
		//const char* polygonTypeStrings[] = { "Fill", "Line", "Point"};
		//const char* currentPolygonTypeString = polygonTypeStrings[(int)Renderer::GetPolygonMode()];
		//if (ImGui::BeginCombo("##PolygonType", currentPolygonTypeString))
		//{
		//	for (int i = 0; i < 3; i++)
		//	{
		//		bool isSelected = currentPolygonTypeString == polygonTypeStrings[i];
		//		if (ImGui::Selectable(polygonTypeStrings[i], isSelected))
		//		{
		//			currentPolygonTypeString = polygonTypeStrings[i];
		//			Renderer::SetPolygonMode((RendererAPI::PolygonMode)i);
		//		}

		//		if (isSelected)
		//		{
		//			ImGui::SetItemDefaultFocus();
		//		}
		//	}

		//	ImGui::EndCombo();
		//}
		ImGui::PopItemWidth();

		/* ---------- PostProcessing ---------- */
		ImGui::SameLine();
		bool ppEnabled = m_EditorCamera.IsPostProcessEnabled();
		if (ImGui::Checkbox("Post Processing", &ppEnabled))
		{
			m_EditorCamera.SetIsPostProcessEnabled(ppEnabled);
		}

		/* ---------- PLAY / STOP ---------- */
		float size = ImGui::GetWindowHeight() - 2 * padding;
		std::shared_ptr<ImGuiImage> icon = m_SceneState == SceneState::Edit ? m_IconPlay : m_IconStop;
		ImGui::SetCursorPosX((ImGui::GetWindowContentRegionMax().x * 0.5f) - (size * 0.5f));
		ImGui::SetCursorPosY(padding);
		if (ImGui::ImageButton("##PlayPause", (ImTextureID)icon->GetHandle(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tintColor) && toolbarEnabled)
		{
			if (m_SceneState == SceneState::Edit)
			{
				OnScenePlay();
			}
			else if (m_SceneState == SceneState::Play)
			{
				OnSceneStop();
			}
		}

		if (!toolbarEnabled)
		{
			ImGui::BeginDisabled();
		}

		/* ---------- EDITOR CAMERA ---------- */
		ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 240);
		ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.5 - ImGui::GetTextLineHeightWithSpacing() * 0.5);
		bool isLocked = m_EditorCamera.IsRotationLocked();
		if (ImGui::Checkbox("Lock Rotation", &isLocked))
		{
			m_EditorCamera.SetRotationLock(isLocked);
		}

		ImGui::PushItemWidth(-1);
		ImGui::SameLine(0);
		ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.5 - ImGui::GetTextLineHeightWithSpacing() * 0.5);
		const char* projectionTypeStrings[] = { "Perspective", "Orthographic" };
		const char* currentProjectionTypeString = projectionTypeStrings[(int)m_EditorCamera.GetProjectionType()];
		if (ImGui::BeginCombo("##Projection", currentProjectionTypeString))
		{
			for (int i = 0; i < 2; i++)
			{
				bool isSelected = currentProjectionTypeString == projectionTypeStrings[i];
				if (ImGui::Selectable(projectionTypeStrings[i], isSelected))
				{
					currentProjectionTypeString = projectionTypeStrings[i];
					m_EditorCamera.SetProjectionType((EditorCamera::ProjectionType)i);
				}

				if (isSelected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}

			ImGui::EndCombo();
		}
		ImGui::PopItemWidth();

		if (!toolbarEnabled)
		{
			ImGui::EndDisabled();
		}

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor(3);

		ImGui::End();
	}
}
