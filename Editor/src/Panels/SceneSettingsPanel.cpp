#include "Editor/src/Panels/SceneSettingsPanel.h"

#include "Editor/src/Utils/ImGuiUtils.h"

#include "Atlas/src/Scene/Entity.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <glm/gtc/type_ptr.hpp>

namespace Atlas
{
	SceneSettingsPanel::SceneSettingsPanel(const std::shared_ptr<Scene>& context)
	{
		SetContext(context);
	}

	void SceneSettingsPanel::SetContext(const std::shared_ptr<Scene>& context)
	{
		m_Context = context;
	}

	void SceneSettingsPanel::OnImGuiRender()
	{
		ImGui::Begin("Scene Settings");

		const ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding;
		ImVec2 contentRegionAvailable = ImGui::GetContentRegionAvail();
		float lineHeight = ImGui::GetFontSize() + GImGui->Style.FramePadding.y * 2.0f;
		std::string sectionName;
		bool open;

		sectionName = "Primary Camera";
		open = ImGui::TreeNodeEx(sectionName.c_str(), treeNodeFlags);
		if (open)
		{
			DrawPrimaryCameraSelection();
			ImGui::TreePop();
		}

		ImGui::Separator();

		sectionName = "Graphics Settings";
		open = ImGui::TreeNodeEx(sectionName.c_str(), treeNodeFlags);
		if (open)
		{
			DrawGraphicsSettings();
			ImGui::TreePop();
		}

		ImGui::End();
	}

	void SceneSettingsPanel::DrawPrimaryCameraSelection()
	{
		std::vector<Entity*> cameras = m_Context->GetCameras();

		std::vector<const char*> cameraTagStrings;
		cameraTagStrings.reserve(cameras.size() + 1);
		cameraTagStrings.push_back("None");
		const char* currentCameraTagString = cameraTagStrings[0];

		for (int i = 0; i < cameras.size(); i++)
		{
			Entity* camera = cameras[i];

			cameraTagStrings.push_back(camera->GetComponent<TagComponent>().Tag.c_str());
			if (camera == m_Context->GetPrimaryCamera())
			{
				currentCameraTagString = cameraTagStrings[i + 1];
			}
		}

		if (ImGuiUtils::BeginCombo("Camera", *currentCameraTagString))
		{
			for (int i = 0; i < cameraTagStrings.size(); i++)
			{
				bool isSelected = currentCameraTagString == cameraTagStrings[i];
				if (ImGui::Selectable(cameraTagStrings[i], isSelected))
				{
					currentCameraTagString = cameraTagStrings[i];
					m_Context->SetPrimaryCamera(i == 0 ? nullptr : cameras[i - 1]);
				}

				if (isSelected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}

			ImGuiUtils::EndCombo();
		}
	}

	void SceneSettingsPanel::DrawGraphicsSettings()
	{
		//const char* bufferTypeStrings[] = { "Final", "EntityID", "Position", "Normal", "Albedo", "Material", "BrightColors", "SSAO" };
		const char* bufferTypeStrings[] = { "Final" };
		const char* currentBufferTypeString = bufferTypeStrings[(int)Renderer::GetDisplayedBuffer()];
		if (ImGuiUtils::BeginCombo("Render Buffer", *currentBufferTypeString))
		{
			for (int i = 0; i < sizeof(bufferTypeStrings) / sizeof(bufferTypeStrings[0]); i++)
			{
				bool isSelected = currentBufferTypeString == bufferTypeStrings[i];
				if (ImGui::Selectable(bufferTypeStrings[i], isSelected))
				{
					currentBufferTypeString = bufferTypeStrings[i];
					Renderer::SetDisplayedBuffer((Renderer::RenderBuffers)i);
				}

				if (isSelected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}

			ImGuiUtils::EndCombo();
		}
	}
}