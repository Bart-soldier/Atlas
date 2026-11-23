#include "EditorLayer.h"

#include "Atlas/Utils/PlatformUtils.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <Atlas/Renderer/Renderer.h>

namespace Atlas
{
	EditorLayer::EditorLayer()
		: Layer("EditorLayer")
	{}

	void EditorLayer::OnAttach()
	{
	}

	void EditorLayer::OnDetach()
	{
	}

	void EditorLayer::OnUpdate(Timestep ts)
	{
	}

	void EditorLayer::OnEvent(Event& e)
	{
		//if (m_SceneState == SceneState::Edit && m_ViewportHovered)
		//{
		//	m_EditorCamera.OnEvent(e);
		//}

		//EventDispatcher dispatcher(e);
		//dispatcher.Dispatch<WindowMovedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnWindowMoved));
		//dispatcher.Dispatch<KeyPressedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnKeyPressed));
		//dispatcher.Dispatch<MouseButtonPressedEvent>(ATLAS_BIND_EVENT_FN(EditorLayer::OnMouseButtonPressed));
	}

	void EditorLayer::OnImGuiRender()
	{
		DrawDockspace();
		DrawSceneWindow();
		DrawEntitiesWindow();
		DrawPropertiesWindow();
		DrawStatsWindow();
		DrawContentBrowserWindow();
		DrawSettingsWindow();
		DrawToolbar();
	}

	void EditorLayer::DrawDockspace()
	{
		static bool dockspaceOpen = true;
		constexpr ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		windowFlags |= ImGuiWindowFlags_NoBackground;
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

		ImGui::Begin("DockSpace Demo", &dockspaceOpen, windowFlags);
		ImGui::PopStyleVar(3);

		if (ImGui::BeginMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				ImGui::MenuItem("New Scene");
				ImGui::MenuItem("Open Scene...");
				ImGui::MenuItem("Save Scene");
				ImGui::Separator();
				ImGui::MenuItem("Exit");
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("View"))
			{
				ImGui::MenuItem("Scene");
				ImGui::MenuItem("Entities");
				ImGui::MenuItem("Properties");
				ImGui::MenuItem("Content Browser");
				ImGui::EndMenu();
			}
			ImGui::EndMenuBar();
		}

		if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable)
		{
			const ImGuiID dockspaceId = ImGui::GetID("MyDockSpace");
			ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), dockspaceFlags);

			static bool layoutCreated = false;
			if (!layoutCreated)
			{
				layoutCreated = true;
				ImGui::DockBuilderRemoveNode(dockspaceId);
				ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
				ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->Size);

				ImGuiID centralId = dockspaceId;
				ImGuiID leftId = 0;
				ImGuiID rightId = 0;
				ImGuiID bottomId = 0;
				ImGuiID toolbarId = 0;
				ImGui::DockBuilderSplitNode(centralId, ImGuiDir_Left, 0.20f, &leftId, &centralId);
				ImGui::DockBuilderSplitNode(centralId, ImGuiDir_Right, 0.20f, &rightId, &centralId);
				ImGui::DockBuilderSplitNode(centralId, ImGuiDir_Down, 0.20f, &bottomId, &centralId);
				ImGui::DockBuilderSplitNode(centralId, ImGuiDir_Up, 0.05f, &toolbarId, &centralId);

				ImGui::DockBuilderDockWindow("Entities", leftId);
				ImGui::DockBuilderDockWindow("Stats", leftId);
				ImGui::DockBuilderDockWindow("Properties", rightId);
				ImGui::DockBuilderDockWindow("Settings", rightId);
				ImGui::DockBuilderDockWindow("Content Browser", bottomId);
				ImGui::DockBuilderDockWindow("Toolbar", toolbarId);
				ImGui::DockBuilderDockWindow("Scene", centralId);
				ImGui::DockBuilderFinish(dockspaceId);
			}
		}

		ImGui::End();
	}

	void EditorLayer::DrawSceneWindow()
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::SetNextWindowBgAlpha(0.0f);
		ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoBackground);
		const ImVec2 viewportSize = ImGui::GetContentRegionAvail();
		if (void* viewportTexture = Renderer::GetViewportTexture())
		{
			ImGui::Image(viewportTexture, viewportSize, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
		}
		ImGui::End();
		ImGui::PopStyleVar();
	}

	void EditorLayer::DrawEntitiesWindow()
	{
		ImGui::Begin("Entities");
		ImGui::TextDisabled("Scene entities");
		ImGui::Separator();
		ImGui::BulletText("Rotating Quad");
		ImGui::End();
	}

	void EditorLayer::DrawPropertiesWindow()
	{
		ImGui::Begin("Properties");
		ImGui::TextDisabled("Entity properties");
		ImGui::Separator();
		ImGui::Text("No entity selected");
		ImGui::End();
	}

	void EditorLayer::DrawStatsWindow()
	{
		ImGui::Begin("Stats");
		ImGui::Text("Renderer: Vulkan");
		ImGui::Text("Draw calls: --");
		ImGui::Text("Frame time: --");
		ImGui::End();
	}

	void EditorLayer::DrawContentBrowserWindow()
	{
		ImGui::Begin("Content Browser");
		ImGui::TextDisabled("Assets");
		ImGui::Separator();
		ImGui::Text("No content browser is connected yet.");
		ImGui::End();
	}

	void EditorLayer::DrawSettingsWindow()
	{
		ImGui::Begin("Settings");
		ImGui::TextDisabled("Editor settings");
		static bool vsync = true;
		ImGui::Checkbox("VSync", &vsync);
		ImGui::End();
	}

	void EditorLayer::DrawToolbar()
	{
		ImGui::Begin("Toolbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollbar);
		ImGui::Button("Play");
		ImGui::SameLine();
		ImGui::Button("Stop");
		ImGui::SameLine();
		ImGui::TextDisabled("Edit mode");
		ImGui::End();
	}
}
