#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Scene/Scene.h"
#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Editor/src/Utils/ImGuiImage.h"

#include <glm/gtc/type_ptr.hpp>

namespace Atlas
{
	class SceneHierarchyPanel
	{
	public:
		SceneHierarchyPanel();
		SceneHierarchyPanel(const std::shared_ptr<Scene>& context);

		void SetContext(const std::shared_ptr<Scene>& context);

		Entity* GetSelectedEntity() const { return m_SelectedEntity; }
		void SelectEntity(Entity* entity);
		void DuplicateSelectedEntity();
		void DestroySelectedEntity();

		void SetDeferredOperationCallback(std::function<void(std::function<void()>)> callback) { m_DeferredOpCallback = callback; }

		void OnImGuiRender();

	private:
		template<typename T>
		void DisplayAddComponentEntry(const std::string& entryName);

		template<typename T, typename T2>
		void DisplayAddComponentEntryIfOther(const std::string& entryName);
		template<typename T, typename T2>
		void DisplayAddComponentEntryIfNoOther(const std::string& entryName);

		void DrawEntityNode(Entity* entity);
		void DrawComponents(Entity* entity);

		template<typename T, typename UIFunction>
		static void DrawComponent(const std::string& name, Entity* entity, UIFunction uiFunction, std::function<void(std::function<void()>)> deferredOpCallback = nullptr);

		template<typename T>
		static void DrawScriptFieldEditor(const std::string& name, ScriptFieldInstance& fieldInstance, bool fieldInstanceFound);
		template<typename T>
		static void DrawScriptFieldRuntime(const std::string& name, const std::shared_ptr<ScriptInstance>& scriptInstance);

		std::shared_ptr<Scene> m_Context;
		Entity* m_SelectedEntity;

		std::function<void(std::function<void()>)> m_DeferredOpCallback;

		// TODO: This should be in asset manager
		void InitializeDummyTexture();
		void InitializeTextureImages();

		std::shared_ptr<ImGuiImage> m_DummyTexture;
		std::unordered_map<uint32_t, std::shared_ptr<ImGuiImage>> m_TextureImages;
	};
}