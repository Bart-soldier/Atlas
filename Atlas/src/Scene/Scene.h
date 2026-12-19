#pragma once

#include "Atlas/src/Core/Timestep.h"
#include "Atlas/src/Core/UUID.h"

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Renderer/EditorCamera.h"

#include "Atlas/src/Scene/Components.h"

#include <entt/entt.hpp>

namespace Atlas
{
	class Entity;

	class Scene
	{
	public:
		Scene();
		Scene(std::string name);
		~Scene();

		static std::shared_ptr<Scene> Copy(std::shared_ptr<Scene> other);

		void OnRuntimeStart();
		void OnRuntimeStop();

		void OnUpdateRuntime (Timestep ts);
		void OnUpdateEditor  (Timestep ts, EditorCamera& camera, Entity* selectedEntity);
		void OnViewportResize(uint32_t width, uint32_t height);

		Entity* CreateEntity(
			const std::string& name              = std::string(),
			      UUID         parentUUID        = UUID::Null,
			      bool         active            = true,
			      bool         activeInHierarchy = true
		);
		Entity* CreateEntity(
			      UUID         uuid,
			const std::string& name               = std::string(),
			      UUID         parentUUID         = UUID::Null,
			      bool         active             = true,
			      bool         activeInHierarchy  = true
		);
		Entity* DuplicateEntity(Entity* entity, Entity* parent = nullptr);
		
		void DestroyEntity     (Entity* entity, bool isRoot = true);
		void DestroyAllEntities();

		Entity*   GetEntity         (UUID uuid)                 const;
		Entity*   GetEntity         (entt::entity entityHandle) const;
		glm::mat4 GetEntityTransform(Entity* entity)            const;

		std::string const GetName() { return m_Name; }

		Entity*              GetPrimaryCamera();
		void                 SetPrimaryCamera(Entity* entity);
		std::vector<Entity*> GetCameras();

		// TODO: Remove this once we don't always rebuild scripts
		bool HasScriptsAttached() const;

	private:
		static void DestroyScriptInstance(ScriptComponent& sc);

		void DrawSceneForward(const glm::vec3& cameraPosition, bool isEditor, Entity* selectedEntity);
		void DrawEntity(Entity* entity);
		void DrawSelectedEntity(std::vector<Entity*> entities);
		void DrawSelectedEntityOutline(std::vector<Entity*> entities);

		template<typename T>
		void DrawComponent(Entity* entity, const glm::mat4& transform, const T& component);

		template<typename T>
		void OnComponentAdded(Entity* entity, T& component);

		template<typename... Component>
		void OnComponentRemoved(Entity* entity, ComponentGroup<Component...>);

		template<typename T>
		void OnComponentRemoved(Entity* entity, T& component);

		std::string m_Name;

		entt::registry                            m_Registry;
		std::unordered_map<UUID, Entity*>         m_EntityUUIDMap;
		std::unordered_map<entt::entity, Entity*> m_EntityHandleMap;

		Entity* m_PrimaryCamera = nullptr;

		uint32_t m_ViewportWidth  = 0;
		uint32_t m_ViewportHeight = 0;

		friend class Entity;
		friend class SceneSerializer;
		friend class SceneHierarchyPanel;
		friend class SceneSettingsPanel;
	};
}
