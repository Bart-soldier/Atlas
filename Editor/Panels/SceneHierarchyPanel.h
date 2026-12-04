#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Scene/Scene.h"
#include "Atlas/Scene/Entity.h"

#include <glm/gtc/type_ptr.hpp>

namespace Atlas
{
	class SceneHierarchyPanel
	{
	public:
		SceneHierarchyPanel() = default;
		SceneHierarchyPanel(const std::shared_ptr<Scene>& context);

		void SetContext(const std::shared_ptr<Scene>& context);

		Entity* GetSelectedEntity() const { return m_SelectedEntity; }
		void SelectEntity(Entity* entity);
		void DuplicateSelectedEntity();
		void DestroySelectedEntity();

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
		static void DrawComponent(const std::string& name, Entity* entity, UIFunction uiFunction);

		std::shared_ptr<Scene> m_Context;
		Entity* m_SelectedEntity;
	};
}