#include "Editor/src/Panels/SceneHierarchyPanel.h"

#include "Atlas/src/Scene/Components.h"
#include "Atlas/src/Utils/PlatformUtils.h"
#include "Atlas/src/Renderer/SubTexture2D.h"
#include "Atlas/src/Scripting/ScriptEngine.h"
#include "Atlas/src/Project/Project.h"
#include "Atlas/src/ImGui/ImGuiLayer.h"

#include "Editor/src/Utils/ImGuiUtils.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace Atlas
{
	SceneHierarchyPanel::SceneHierarchyPanel()
	{
		InitializeDummyTexture();
	}

	SceneHierarchyPanel::SceneHierarchyPanel(const std::shared_ptr<Scene>& context)
	{
		InitializeDummyTexture();

		SetContext(context);
	}

	void SceneHierarchyPanel::SetContext(const std::shared_ptr<Scene>& context)
	{
		m_Context = context;
		m_SelectedEntity = nullptr;

		InitializeTextureImages();
	}

	void SceneHierarchyPanel::SelectEntity(Entity* entity)
	{
		m_SelectedEntity = entity;
	}

	void SceneHierarchyPanel::DuplicateSelectedEntity()
	{
		if (m_SelectedEntity)
		{
			Entity* newEntity = m_Context->DuplicateEntity(m_SelectedEntity);
			m_SelectedEntity = newEntity;
		}
	}

	void SceneHierarchyPanel::DestroySelectedEntity()
	{
		if (m_SelectedEntity && m_DeferredOpCallback)
		{
			Entity* entityToDelete = m_SelectedEntity;
			m_DeferredOpCallback([this, entityToDelete]() {
				m_Context->DestroyEntity(entityToDelete);
				if (m_SelectedEntity == entityToDelete)
				{
					m_SelectedEntity = nullptr;
				}
			});
		}
	}

	void SceneHierarchyPanel::OnImGuiRender()
	{
		ImGui::Begin("Scene Hierarchy");

		if (m_Context)
		{
			auto& name = m_Context->m_Name;
			char buffer[256];
			memset(buffer, 0, sizeof(buffer));
			strcpy_s(buffer, sizeof(buffer), name.c_str());
			if (ImGui::InputText("##Name", buffer, sizeof(buffer)))
			{
				name = std::string(buffer);
			}

			for (auto& [handle, entity] : m_Context->m_EntityHandleMap)
			{
				if (!entity->GetParentUUID())
				{
					DrawEntityNode(entity);
				}
			}

			if ((ImGui::IsMouseDown(0) || ImGui::IsMouseDown(1)) && ImGui::IsWindowHovered())
			{
				m_SelectedEntity = nullptr;
			}

			// Right-click on blank space
			if (ImGui::BeginPopupContextWindow(0, 1 | ImGuiPopupFlags_NoOpenOverItems))
			{
				if (ImGui::MenuItem("Create Entity"))
				{
					m_Context->CreateEntity("Untitled Entity");
				}

				ImGui::EndPopup();
			}

			ImGui::Dummy({ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y});

			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE_HIERARCHY_ENTITY", ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
				{
					Entity* droppedEntity = (Entity*)payload->Data;
					m_Context->GetEntity(droppedEntity->GetHandle())->SetParentUUID(UUID::Null);
				}
				ImGui::EndDragDropTarget();
			}
		}

		ImGui::End();

		ImGui::Begin("Properties");
		if (m_SelectedEntity)
		{
			DrawComponents(m_SelectedEntity);
		}

		ImGui::End();
	}

	void SceneHierarchyPanel::DrawEntityNode(Entity* entity)
	{
		auto& tag = entity->GetComponent<TagComponent>().Tag;

		ImGuiTreeNodeFlags flags = ((m_SelectedEntity == entity) ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;
		flags |= ImGuiTreeNodeFlags_SpanAvailWidth;
		
		bool activeInHierarchy = entity->GetActiveInHierarchy();

		if (!activeInHierarchy)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiLayer::GetColorPalette().Disabled);
		}
		bool opened = ImGui::TreeNodeEx((void*)(uint64_t)(uint32_t)entity->GetHandle(), flags, tag.c_str());
		if (!activeInHierarchy)
		{
			ImGui::PopStyleColor();
		}

		if (ImGui::IsItemClicked())
		{
			m_SelectedEntity = entity;
		}

		bool entityDeleted = false;
		if (ImGui::BeginPopupContextItem())
		{
			m_SelectedEntity = entity;

			if (ImGui::MenuItem("Create Entity"))
			{
				m_Context->CreateEntity("Untitled Entity", entity->GetUUID());
			}

			if (ImGui::MenuItem("Duplicate Entity"))
			{
				DuplicateSelectedEntity();
			}

			if (ImGui::MenuItem("Delete Entity"))
			{
				entityDeleted = true;
			}

			ImGui::EndPopup();
		}

		if (ImGui::BeginDragDropSource())
		{
			ImGui::SetDragDropPayload("SCENE_HIERARCHY_ENTITY", entity, sizeof(Entity));
			ImGui::EndDragDropSource();
		}

		if (opened)
		{
			for (Entity* child : entity->GetDirectChildren())
			{
				DrawEntityNode(child);
			}

			ImGui::TreePop();
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE_HIERARCHY_ENTITY", ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
			{
				Entity* droppedEntity = (Entity*)payload->Data;
				m_Context->GetEntity(droppedEntity->GetHandle())->SetParentUUID(entity->GetUUID());
			}
			ImGui::EndDragDropTarget();
		}

		if (entityDeleted && m_DeferredOpCallback)
		{
			Entity* entityToDelete = entity;
			m_DeferredOpCallback([this, entityToDelete]() {
				m_Context->DestroyEntity(entityToDelete);
				if (m_SelectedEntity == entityToDelete)
				{
					m_SelectedEntity = nullptr;
				}
			});
		}
	}

	void SceneHierarchyPanel::DrawComponents(Entity* entity)
	{
		ImVec2 padding = ImGui::GetStyle().FramePadding;
		ImVec2 buttonLabelSize = ImGui::CalcTextSize("Add Component", NULL, true);
		ImVec2 buttonSize = ImGui::CalcItemSize({0, 0}, buttonLabelSize.x + padding.x * 2.0f, buttonLabelSize.y + padding.y * 2.0f);

		if (entity->HasComponent<ActiveComponent>())
		{
			bool active = entity->GetActive();
			if (ImGui::Checkbox("##Active", &active))
			{
				entity->SetActive(active);
			}

			ImGui::SameLine();
		}

		if (entity->HasComponent<TagComponent>())
		{
			ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - buttonSize.x - padding.x);
			auto& tag = entity->GetComponent<TagComponent>().Tag;

			char buffer[256];
			memset(buffer, 0, sizeof(buffer));
			strcpy_s(buffer, sizeof(buffer), tag.c_str());
			if (ImGui::InputText("##Tag", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue))
			{
				tag = std::string(buffer);
			}
		}

		ImGui::PopItemWidth();

		ImGui::SameLine();

		if (ImGui::Button("Add Component"))
		{
			ImGui::OpenPopup("AddComponent");
		}

		if (ImGui::BeginPopup("AddComponent"))
		{
			DisplayAddComponentEntry<TransformComponent>     ("Transform");
			DisplayAddComponentEntry<CameraComponent>        ("Camera");
			DisplayAddComponentEntry<SpriteRendererComponent>("Sprite Renderer");
			DisplayAddComponentEntry<ScriptComponent>        ("Script");

			ImGui::EndPopup();
		}

		DrawComponent<TransformComponent>("Transform", entity, [](auto& component)
		{
			ImGuiUtils::DragFloat3("Translation", component.Translation, 0.0f, 0.1f);
			glm::vec3 rotation = glm::degrees(component.Rotation);
			ImGuiUtils::DragFloat3("Rotation", rotation, 0.0f, 0.1f);
			component.Rotation = glm::radians(rotation);
			ImGuiUtils::DragFloat3("Scale", component.Scale, 1.0f, 0.1f);
		}, m_DeferredOpCallback);

		DrawComponent<CameraComponent>("Camera", entity, [](auto& component)
		{
			auto& camera = component.Camera;

			ImGui::Separator();

			const char* projectionTypeStrings[] = { "Perspective", "Orthographic" };
			const char* currentProjectionTypeString = projectionTypeStrings[(int)camera.GetProjectionType()];
			if (ImGuiUtils::BeginCombo("Projection", *currentProjectionTypeString))
			{
				for (int i = 0; i < 2; i++)
				{
					bool isSelected = currentProjectionTypeString == projectionTypeStrings[i];
					if (ImGui::Selectable(projectionTypeStrings[i], isSelected))
					{
						currentProjectionTypeString = projectionTypeStrings[i];
						camera.SetProjectionType((SceneCamera::ProjectionType)i);
					}

					if (isSelected)
					{
						ImGui::SetItemDefaultFocus();
					}
				}

				ImGuiUtils::EndCombo();
			}

			if (camera.GetProjectionType() == SceneCamera::ProjectionType::Perspective)
			{
				float perspectiveVerticalFov = glm::degrees(camera.GetPerspectiveVerticalFOV());
				if (ImGuiUtils::DragFloat("Vertical FOV", perspectiveVerticalFov, 45.0f))
				{
					camera.SetPerspectiveVerticalFOV(glm::radians(perspectiveVerticalFov));
				}

				float perspectiveNear = camera.GetPerspectiveNearClip();
				if (ImGuiUtils::DragFloat("Near", perspectiveNear, 0.01f))
				{
					camera.SetPerspectiveNearClip(perspectiveNear);
				}

				float perspectiveFar = camera.GetPerspectiveFarClip();
				if (ImGuiUtils::DragFloat("Far", perspectiveFar, 1000.0f))
				{
					camera.SetPerspectiveFarClip(perspectiveFar);
				}
			}

			if (camera.GetProjectionType() == SceneCamera::ProjectionType::Orthographic)
			{
				float orthoSize = camera.GetOrthographicSize();
				if (ImGuiUtils::DragFloat("Size", orthoSize, 10.0f))
				{
					camera.SetOrthographicSize(orthoSize);
				}

				float orthoNear = camera.GetOrthographicNearClip();
				if (ImGuiUtils::DragFloat("Near", orthoNear, -1.0f))
				{
					camera.SetOrthographicNearClip(orthoNear);
				}

				float orthoFar = camera.GetOrthographicFarClip();
				if (ImGuiUtils::DragFloat("Far", orthoFar, 1.0f))
				{
					camera.SetOrthographicFarClip(orthoFar);
				}

				ImGuiUtils::Checkbox("Fixed Aspect Ratio", component.FixedAspectRatio);
			}
		}, m_DeferredOpCallback);

		DrawComponent<SpriteRendererComponent>("Sprite Renderer", entity, [this](auto& component)
		{
			ImGuiUtils::ColorEdit4("Color", *glm::value_ptr(component.Color));

			const char* renderTypeStrings[] = { "Square", "Circle" };
			const char* currentRenderTypeString = renderTypeStrings[(int)component.Type];
			if (ImGuiUtils::BeginCombo("Render Type", *currentRenderTypeString))
			{
				for (int i = 0; i < 2; i++)
				{
					bool isSelected = currentRenderTypeString == renderTypeStrings[i];
					if (ImGui::Selectable(renderTypeStrings[i], isSelected))
					{
						currentRenderTypeString = renderTypeStrings[i];
						component.Type = ((SpriteRendererComponent::RenderType)i);
					}

					if (isSelected)
					{
						ImGui::SetItemDefaultFocus();
					}
				}

				ImGuiUtils::EndCombo();
			}

			ImGui::Separator();

			if (component.Type == SpriteRendererComponent::RenderType::Square)
			{
				std::shared_ptr<ImGuiImage> texture = m_DummyTexture;

				if (component.Texture)
				{
					if (auto it = m_TextureImages.find(component.Texture->GetRendererID()); it != m_TextureImages.end())
					{
						texture = it->second;
					}
				}

				ImGuiUtils::BeginTextureViewer("Texture", texture, 150.0, 150.0, true);

				if (ImGui::BeginDragDropTarget())
				{
					if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
					{
						const wchar_t* path = (const wchar_t*)payload->Data;
						std::filesystem::path payloadPath(path);

						std::shared_ptr<ImGuiImage> image = ImGuiImage::Create(payloadPath.string(), true);
						if (image->IsLoaded())
						{
							m_TextureImages[image->GetRendererID()] = image;

							component.Texture     = image->GetTexture();
							component.SpriteSheet = false;
							component.SubTexture  = nullptr;
						}
					}
					ImGui::EndDragDropTarget();
				}

				if (ImGuiUtils::EndTextureViewer(component.Texture))
				{
					if (m_DeferredOpCallback)
					{
						auto texture = component.Texture;
						m_DeferredOpCallback([this, texture]() {
							m_TextureImages.erase(texture->GetRendererID());
						});
					}
					component.ResetTextureValues();
				}

				if (component.Texture)
				{
					ImGuiUtils::DragFloat("Tiling Factor", component.TilingFactor, 1.0f, 0.1f, 0.0f, 100.0f);
					if (ImGuiUtils::Checkbox("Sprite Sheet", component.SpriteSheet))
					{
						component.SubTexture = component.SpriteSheet ?
							SubTexture2D::CreateFromCoords(component.Texture, component.SubTextureCoords, component.SubTextureCellSize, component.SubTextureSpriteSize)
							: nullptr;
					}

					if (component.SpriteSheet)
					{
						if (ImGuiUtils::DragFloat2("Sprite Coords",    component.SubTextureCoords,     0.0f , 1.0f, 0.0f) ||
							ImGuiUtils::DragFloat2("Sprite Cell Size", component.SubTextureCellSize,   32.0f, 1.0f, 0.0f) ||
							ImGuiUtils::DragFloat2("Sprite Size",      component.SubTextureSpriteSize, 1.0f , 1.0f, 0.0f))
						{
							component.SubTexture = SubTexture2D::CreateFromCoords(component.Texture, component.SubTextureCoords, component.SubTextureCellSize, component.SubTextureSpriteSize);
						}

						ImGuiUtils::Checkbox("Animated", component.Animated);

						if (component.Animated)
						{
							ImGuiUtils::Checkbox ("Animate Horizontally", component.AnimationHorizontal);
							ImGuiUtils::DragFloat("Animation Speed (ms)", component.AnimationSpeedMs, 30.0f, 1.0f, 1.0f);
							ImGuiUtils::DragInt  ("Number of Frames",     component.AnimationFrames , 1    , 1.0f, 1   );
						}
					}
				}
			}

			if (component.Type == SpriteRendererComponent::RenderType::Circle)
			{
				ImGuiUtils::DragFloat("Thickness", component.Thickness, 1.0f, 0.025f, 0.0f, 1.0f);
				ImGuiUtils::DragFloat("Fade", component.Fade, 0.005f, 0.00025f, 0.0f, 1.0f);
			}
		}, m_DeferredOpCallback);

		DrawComponent<ScriptComponent>("Script", entity, [](auto& component)
		{
			std::vector<std::string> scriptNames = { "None" };
			auto available = ScriptEngine::GetAvailableScriptNames(Project::GetScriptDirectory());
			scriptNames.insert(scriptNames.end(), available.begin(), available.end());

			const char* currentScript = component.ScriptName.empty() ? "None" : component.ScriptName.c_str();

			if (ImGuiUtils::BeginCombo("Scripts", *currentScript))
			{
				for (const auto& name : scriptNames)
				{
					bool isSelected = (component.ScriptName == name) || (component.ScriptName.empty() && name == "None");
					if (ImGui::Selectable(name.c_str(), isSelected))
					{
						std::string newName = (name == "None") ? std::string{} : name;
						if (component.ScriptName != newName)
						{
							component.ScriptName = newName;
							component.Fields.clear();

							if (!component.ScriptName.empty())
							{
								if (auto getFieldsFn = ScriptEngine::GetScriptFieldsFn())
								{
									size_t fieldCount = 0;
									const AtlasScriptFieldDesc* descs = getFieldsFn(component.ScriptName.c_str(), &fieldCount);
									for (size_t i = 0; i < fieldCount; ++i)
									{
										const auto& desc = descs[i];
										ScriptFieldData field{};
										field.Type = desc.Type;
										switch (desc.Type)
										{
											case AtlasFieldType::Bool:  field.Bool  = desc.DefaultValue.Bool;  break;
											case AtlasFieldType::Int:   field.Int   = desc.DefaultValue.Int;   break;
											case AtlasFieldType::Float: field.Float = desc.DefaultValue.Float; break;
											case AtlasFieldType::Vec3:  field.Vec3  = desc.DefaultValue.Vec3;  break;
											default: break;
										}
										component.Fields.emplace(desc.Name, std::move(field));
									}
								}
							}
						}
					}

					if (isSelected)
					{
						ImGui::SetItemDefaultFocus();
					}
				}

				ImGuiUtils::EndCombo();
			}

			static bool s_CreatingScript = false;
			static char s_NewScriptName[128] = "";
			static std::string s_ScriptError;

			if (!s_CreatingScript)
			{
				if (ImGui::Button("Create"))
				{
					s_CreatingScript = true;
					s_NewScriptName[0] = '\0';
					s_ScriptError.clear();
				}
			}
			else
			{
				bool submitted = ImGui::InputText("##NewScriptName", s_NewScriptName, sizeof(s_NewScriptName), ImGuiInputTextFlags_EnterReturnsTrue);

				ImGui::SameLine();
				if (ImGui::Button("Add") || submitted)
				{
					std::string name = s_NewScriptName;
					if (ScriptEngine::CreateScriptFile(name))
					{
						component.ScriptName = name;
						s_NewScriptName[0] = '\0';
						s_ScriptError.clear();
						s_CreatingScript = false;
					}
					else
					{
						s_ScriptError = "Invalid C++ identifier or script already exists.";
					}
				}

				ImGui::SameLine();
				if (ImGui::Button("Cancel"))
				{
					s_NewScriptName[0] = '\0';
					s_ScriptError.clear();
					s_CreatingScript = false;
				}

				if (!s_ScriptError.empty())
				{
					ImGui::TextColored(ImGuiLayer::GetColorPalette().Red, "%s", s_ScriptError.c_str());
				}
			}

			if (!component.ScriptName.empty())
			{
				if (auto getFieldsFn = ScriptEngine::GetScriptFieldsFn())
				{
					size_t fieldCount = 0;
					const AtlasScriptFieldDesc* descs = getFieldsFn(component.ScriptName.c_str(), &fieldCount);
					for (size_t i = 0; i < fieldCount; ++i)
					{
						const auto& desc = descs[i];
						auto [it, inserted] = component.Fields.try_emplace(desc.Name);
						if (inserted)
						{
							it->second.Type = desc.Type;
							switch (desc.Type)
							{
								case AtlasFieldType::Bool:  it->second.Bool  = desc.DefaultValue.Bool;  break;
								case AtlasFieldType::Int:   it->second.Int   = desc.DefaultValue.Int;   break;
								case AtlasFieldType::Float: it->second.Float = desc.DefaultValue.Float; break;
								case AtlasFieldType::Vec3:  it->second.Vec3  = desc.DefaultValue.Vec3;  break;
								default: break;
							}
						}
						else if (it->second.Type == AtlasFieldType::None)
						{
							it->second.Type = desc.Type;
						}
					}
				}

				for (auto& [name, data] : component.Fields)
				{
					switch (data.Type)
					{
					case AtlasFieldType::Bool:
						ImGuiUtils::Checkbox (name, data.Bool);
						break;
					case AtlasFieldType::Int:
						ImGuiUtils::DragInt  (name, data.Int,   0,    1.0f);
						break;
					case AtlasFieldType::Float:
						ImGuiUtils::DragFloat(name, data.Float, 0.0f, 1.0f);
						break;
					default:
						ATLAS_CORE_ERROR("Script variable {0} has a type not yet supported.", name);
						break;
					}
				}
			}
		}, m_DeferredOpCallback);
	}

	template<typename T, typename UIFunction>
	void SceneHierarchyPanel::DrawComponent(const std::string& name, Entity* entity, UIFunction uiFunction, std::function<void(std::function<void()>)> deferredOpCallback)
	{
		const ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding;
		if (entity->HasComponent<T>())
		{
			auto& component = entity->GetComponent<T>();
			ImVec2 contentRegionAvailable = ImGui::GetContentRegionAvail();

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{ 4, 4 });
			float lineHeight = GImGui->Font->LegacySize + GImGui->Style.FramePadding.y * 2.0f;
			ImGui::Separator();
			bool open = ImGui::TreeNodeEx((void*)typeid(T).hash_code(), treeNodeFlags, name.c_str());
			ImGui::PopStyleVar();
			ImGui::SameLine(contentRegionAvailable.x - lineHeight * 0.5f);
			if (ImGui::Button("+", ImVec2{ lineHeight, lineHeight }))
			{
				ImGui::OpenPopup("ComponentSettings");
			}

			bool removeComponent = false;
			if (ImGui::BeginPopup("ComponentSettings"))
			{
				if (!std::is_same<T, TransformComponent>::value && ImGui::MenuItem("Remove component"))
				{
					removeComponent = true;
				}

				ImGui::EndPopup();
			}

			if (open)
			{
				uiFunction(component);
				ImGui::TreePop();
			}

			if (removeComponent && deferredOpCallback)
			{
				deferredOpCallback([entity]() {
					entity->RemoveComponent<T>();
				});
			}
		}
	}

	template<typename T>
	void SceneHierarchyPanel::DisplayAddComponentEntry(const std::string& entryName)
	{
		if (!m_SelectedEntity->HasComponent<T>())
		{
			if (ImGui::MenuItem(entryName.c_str()))
			{
				m_SelectedEntity->AddComponent<T>();
				ImGui::CloseCurrentPopup();
			}
		}
	}

	template<typename T, typename T2>
	void SceneHierarchyPanel::DisplayAddComponentEntryIfOther(const std::string& entryName)
	{
		if (m_SelectedEntity->HasComponent<T2>())
		{
			DisplayAddComponentEntry<T>(entryName);
		}
	}

	template<typename T, typename T2>
	void SceneHierarchyPanel::DisplayAddComponentEntryIfNoOther(const std::string& entryName)
	{
		if (!m_SelectedEntity->HasComponent<T2>())
		{
			DisplayAddComponentEntry<T>(entryName);
		}
	}
	void SceneHierarchyPanel::InitializeDummyTexture()
	{
		TextureSpecification dummyTextureSpecification = TextureSpecification();
		dummyTextureSpecification.GenerateMips = false;
		uint32_t whiteTextureData = 0x00000000;
		m_DummyTexture = ImGuiImage::Create(Texture2D::Create(dummyTextureSpecification, 1, &whiteTextureData));
	}

	void SceneHierarchyPanel::InitializeTextureImages()
	{
		auto view = m_Context->m_Registry.view<SpriteRendererComponent>();
		for (auto entity : view)
		{
			auto& spriteRendererComponent = view.get<SpriteRendererComponent>(entity);

			if (spriteRendererComponent.Texture)
			{
				if (auto it = m_TextureImages.find(spriteRendererComponent.Texture->GetRendererID()); it == m_TextureImages.end())
				{

					std::shared_ptr<ImGuiImage> image = ImGuiImage::Create(spriteRendererComponent.Texture);
					if (image->IsLoaded())
					{
						m_TextureImages[image->GetRendererID()] = image;
					}
				}
			}
		}
	}
}