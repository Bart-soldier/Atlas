#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scene/Scene.h"

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Scene/Components.h"
#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Scene/ScriptableEntity.h"
#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Atlas/assets/scripting/templates/AtlasScriptAPI.h"

namespace Atlas
{
	////////////////////////////////////////////////////////////////////////////////////////
	// DrawComponent ///////////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////

	template<typename T>
	void Scene::DrawComponent(Entity* entity, const glm::mat4& transform, const T& component)
	{
		static_assert(sizeof(T) == 0);
	}

	template<>
	void Scene::DrawComponent<SpriteRendererComponent>(Entity* entity, const glm::mat4& transform, const SpriteRendererComponent& component)
	{
		Renderer::DrawSprite(transform, component, (int)entity->GetHandle());
	}

	//template<>
	//void Scene::DrawComponent<MeshComponent>(Entity* entity, const glm::mat4& transform, const MeshComponent& component)
	//{
	//	MaterialComponent* material = m_Registry.try_get<MaterialComponent>(entity->GetHandle());

	//	Renderer::DrawMesh(transform, component, material, (int)entity->GetHandle());
	//}

	//template<>
	//void Scene::DrawComponent<LightSourceComponent>(Entity* entity, const glm::mat4& transform, const LightSourceComponent& component)
	//{
	//	Renderer::DrawCircle(transform, glm::vec4(component.Light->GetColor(), 1.0f), 0.1f, 0.0f, (int)entity->GetHandle());
	//}

	////////////////////////////////////////////////////////////////////////////////////////
	// Scene class /////////////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////

	Scene::Scene()
	{
		m_Name = "Untitled Scene";
	}

	Scene::Scene(std::string name)
		: m_Name(name)
	{
	}

	Scene::~Scene()
	{
		DestroyAllEntities();
	}

	template<typename... Component>
	static void CopyComponent(entt::registry& dst, entt::registry& src, const std::unordered_map<entt::entity, Entity*>& correspondanceEnttMap)
	{
		([&]()
		{
			auto view = src.view<Component>();
			for (auto srcEntity : view)
			{
				Entity* dstEntity = correspondanceEnttMap.at(srcEntity);

				auto& srcComponent = src.get<Component>(srcEntity);
				dst.emplace_or_replace<Component>(dstEntity->GetHandle(), srcComponent);
			}
		}(), ...);
	}

	template<typename... Component>
	static void CopyComponent(ComponentGroup<Component...>, entt::registry& dst, entt::registry& src, const std::unordered_map<entt::entity, Entity*>& correspondanceEnttMap)
	{
		CopyComponent<Component...>(dst, src, correspondanceEnttMap);
	}

	template<typename... Component>
	static void CopyComponentIfExists(Entity* dst, Entity* src)
	{
		([&]()
		{
			if (src->HasComponent<Component>())
				dst->AddOrReplaceComponent<Component>(src->GetComponent<Component>());
		}(), ...);
	}

	template<typename... Component>
	static void CopyComponentIfExists(ComponentGroup<Component...>, Entity* dst, Entity* src)
	{
		CopyComponentIfExists<Component...>(dst, src);
	}

	std::shared_ptr<Scene> Scene::Copy(std::shared_ptr<Scene> other)
	{
		std::shared_ptr<Scene> newScene = std::make_shared<Scene>();

		newScene->m_Name = other->m_Name;

		newScene->m_ViewportWidth  = other->m_ViewportWidth;
		newScene->m_ViewportHeight = other->m_ViewportHeight;
		newScene->m_EntityHandleMap.reserve(other->m_EntityHandleMap.size());
		newScene->m_EntityUUIDMap  .reserve(other->m_EntityUUIDMap  .size());

		auto& srcSceneRegistry = other   ->m_Registry;
		auto& dstSceneRegistry = newScene->m_Registry;
		std::unordered_map<entt::entity, Entity*> correspondanceEnttMap;
		correspondanceEnttMap.reserve(other->m_EntityHandleMap.size());

		// Create entities in new scene
		for (auto& [handle, entity] : other->m_EntityHandleMap)
		{
			UUID uuid              = srcSceneRegistry.get<IDComponent>    (handle).ID;
			const auto& name       = srcSceneRegistry.get<TagComponent>   (handle).Tag;
			bool active            = srcSceneRegistry.get<ActiveComponent>(handle).Active;
			bool activeInHierarchy = srcSceneRegistry.get<ActiveComponent>(handle).ActiveInHierarchy;
			
			Entity* newEntity = newScene->CreateEntity(uuid, name, UUID::Null, active, activeInHierarchy);
			
			auto& newEntityHierarchyComponent = newEntity->GetComponent<HierarchyComponent>();
			newEntityHierarchyComponent.ParentID            = srcSceneRegistry.get<HierarchyComponent>(handle).ParentID;
			newEntityHierarchyComponent.DirectChildrenUUIDs = srcSceneRegistry.get<HierarchyComponent>(handle).DirectChildrenUUIDs;

			newScene->m_EntityUUIDMap  [uuid]                   = newEntity;
			newScene->m_EntityHandleMap[newEntity->GetHandle()] = newEntity;
			correspondanceEnttMap      [handle]                 = newEntity;
		}

		CopyComponent(AllComponents{}, dstSceneRegistry, srcSceneRegistry, correspondanceEnttMap);

		if (other->m_PrimaryCamera)
		{
			newScene->m_PrimaryCamera = correspondanceEnttMap[other->m_PrimaryCamera->GetHandle()];
		}

		return newScene;
	}

	void Scene::OnRuntimeStart()
	{
		IScriptHost*                       host  = &ScriptEngine::Get();
		ScriptEngine::CreateScriptFn   createFn  =  ScriptEngine::GetCreateScriptFn();
		ScriptEngine::DestroyScriptFn destroyFn  =  ScriptEngine::GetDestroyScriptFn();
		ScriptEngine::ScriptFieldsFn getFieldsFn =  ScriptEngine::GetScriptFieldsFn();

		if (host == nullptr || createFn == nullptr || destroyFn == nullptr)
		{
			return;
		}

		auto view = m_Registry.view<ScriptComponent>();
		for (auto entityID : view)
		{
			Entity* entity = GetEntity(entityID);
			if (entity->GetActiveInHierarchy())
			{
				auto& scriptComponent = view.get<ScriptComponent>(entityID);

				if (!scriptComponent.ScriptName.empty() && createFn)
				{
					scriptComponent.InstantiateScript = [createFn, destroyFn, host, name = scriptComponent.ScriptName]() -> ScriptableEntity*
					{
						Script* rawScript = createFn(name.c_str());
						if (!rawScript)
							return nullptr;

						return new DllScriptWrapper(rawScript, host, destroyFn);
					};

					scriptComponent.DestroyScript = [](ScriptComponent* component)
					{
						delete component->Instance;
						component->Instance = nullptr;
					};

					scriptComponent.Instance = scriptComponent.InstantiateScript();
					if (scriptComponent.Instance)
					{
						scriptComponent.Instance->m_Entity = entity;

						if (getFieldsFn)
						{
							size_t fieldCount = 0;
							const AtlasScriptFieldDesc* descs = getFieldsFn(scriptComponent.ScriptName.c_str(), &fieldCount);

							for (size_t i = 0; i < fieldCount; ++i)
							{
								const auto& desc = descs[i];
								auto it = scriptComponent.Fields.find(desc.Name);
								const ScriptFieldData* data = (it != scriptComponent.Fields.end()) ? &it->second : nullptr;

								const void* src = nullptr;
								size_t size = 0;

								AtlasAssetHandle textureHandle = 0;
								AtlasEntityID entityHandle = 0;
								const char* stringPtr = nullptr;

								switch (desc.Type)
								{
									case AtlasFieldType::Bool:
										src = data ? &data->Bool : &desc.DefaultValue.Bool;
										size = sizeof(bool);
										break;
									case AtlasFieldType::Int:
										src = data ? &data->Int : &desc.DefaultValue.Int;
										size = sizeof(int32_t);
										break;
									case AtlasFieldType::Float:
										src = data ? &data->Float : &desc.DefaultValue.Float;
										size = sizeof(float);
										break;
									case AtlasFieldType::Vec3:
										src = data ? &data->Vec3 : &desc.DefaultValue.Vec3;
										size = sizeof(AtlasVec3);
										break;
									case AtlasFieldType::Entity:
										entityHandle = data ? static_cast<uint64_t>(data->EntityID) : desc.DefaultValue.Entity;
										src = &entityHandle;
										size = sizeof(AtlasEntityID);
										break;
									case AtlasFieldType::Texture:
										//if (data && !data->TexturePath.empty())
										//	textureHandle = host->LoadTexture(data->TexturePath.c_str());
										//else
										//	textureHandle = desc.DefaultValue.Texture;
										//src = &textureHandle;
										//size = sizeof(AtlasAssetHandle);
										break;
									case AtlasFieldType::String:
										stringPtr = data ? data->String.c_str() : desc.DefaultValue.String;
										src = &stringPtr;
										size = sizeof(const char*);
										break;
									default:
										break;
								}

								if (src && size > 0)
									scriptComponent.Instance->SetFieldBytes(desc.Offset, desc.Type, src, size);
							}
						}

						scriptComponent.Instance->OnCreate();
					}
				}
			}
		}
	}

	void Scene::DestroyScriptInstance(ScriptComponent& sc)
	{
		if (!sc.Instance)
			return;

		sc.Instance->OnDestroy();
		if (sc.DestroyScript)
			sc.DestroyScript(&sc);
		else
			delete sc.Instance;

		sc.Instance = nullptr;
	}

	void Scene::OnRuntimeStop()
	{
		auto view = m_Registry.view<ScriptComponent>();
		for (auto entityID : view)
		{
			Entity* entity = GetEntity(entityID);
			if (entity->GetActiveInHierarchy())
			{
				auto& scriptComponent = view.get<ScriptComponent>(entityID);
				DestroyScriptInstance(scriptComponent);
			}
		}
	}

	void Scene::OnUpdateRuntime(Timestep ts)
	{
		auto scriptView = m_Registry.view<ScriptComponent>();
		for (auto entityID : scriptView)
		{
			Entity* entity = GetEntity(entityID);
			if (entity->GetActiveInHierarchy())
			{
				auto& scriptComponent = scriptView.get<ScriptComponent>(entityID);

				if (scriptComponent.Instance)
				{
					scriptComponent.Instance->OnUpdate(ts);
				}
			}
		}

		auto spriteRendererView = m_Registry.view<SpriteRendererComponent>();
		for (auto entityID : spriteRendererView)
		{
			Entity* entity = GetEntity(entityID);
			if (entity->GetActiveInHierarchy())
			{
				auto& spriteRendererComponent = spriteRendererView.get<SpriteRendererComponent>(entityID);
		
				if (spriteRendererComponent.Animated)
				{
					spriteRendererComponent.Animate(ts);
				}
			}
		}

		if (m_PrimaryCamera && m_PrimaryCamera->GetActiveInHierarchy())
		{
			const SceneCamera& camera = m_PrimaryCamera->GetComponent<CameraComponent>().Camera;
			const TransformComponent& cameraTransform = m_PrimaryCamera->GetComponent<TransformComponent>();

			Renderer::BeginScene(camera, cameraTransform);
			DrawSceneForward(cameraTransform.Translation, false, nullptr);
			Renderer::EndScene();
		}
	}

	void Scene::OnUpdateEditor(Timestep ts, EditorCamera& camera, Entity* selectedEntity)
	{

		Renderer::BeginScene(camera);
		DrawSceneForward(camera.GetPosition(), true, selectedEntity);
		Renderer::EndScene();
	}

	void Scene::OnViewportResize(uint32_t width, uint32_t height)
	{
		m_ViewportWidth  = width;
		m_ViewportHeight = height;

		auto view = m_Registry.view<CameraComponent>();
		for (auto entity : view)
		{
			auto& cameraComponent = view.get<CameraComponent>(entity);
		
			if (!cameraComponent.FixedAspectRatio)
			{
				cameraComponent.Camera.SetViewportSize(width, height);
			}
		}
	}

	Entity* Scene::CreateEntity(const std::string& name, UUID parentUUID, bool active, bool activeInHierarchy)
	{
		return CreateEntity(UUID(), name, parentUUID, active, activeInHierarchy);
	}

	Entity* Scene::CreateEntity(UUID uuid, const std::string& name, UUID parentUUID, bool active, bool activeInHierarchy)
	{
		Entity*     entity = new Entity(m_Registry.create(), this);
		            entity->AddComponent<IDComponent>(uuid);
		            entity->AddComponent<ActiveComponent>(active, activeInHierarchy);
		            entity->AddComponent<HierarchyComponent>();
		            entity->AddComponent<TransformComponent>();
		auto& tag = entity->AddComponent<TagComponent>();

		tag.Tag = name.empty() ? "Entity" : name;

		if (parentUUID)
		{
			entity->SetParentUUID(parentUUID);
		}

		m_EntityUUIDMap  [uuid]                = entity;
		m_EntityHandleMap[entity->GetHandle()] = entity;

		return entity;
	}

	Entity* Scene::DuplicateEntity(Entity* entity, Entity* parent)
	{
		std::string name = entity->GetName();
		Entity* newEntity = CreateEntity(
			name,
			parent == nullptr ? entity->GetParentUUID() : UUID::Null,
			entity->GetActive(),
			entity->GetActiveInHierarchy()
		);
		CopyComponentIfExists(AllComponents{}, newEntity, entity);

		for (Entity* child : entity->GetDirectChildren())
		{
			DuplicateEntity(child, newEntity);
		}

		return newEntity;
	}

	void Scene::DestroyEntity(Entity* entity, bool isRoot)
	{
		if (isRoot)
		{
			entity->SetParentUUID(UUID::Null);
		}

		for (Entity* child : entity->GetDirectChildren())
		{
			DestroyEntity(child, false);
		}

		OnComponentRemoved(entity, AllComponents{});
		m_EntityUUIDMap.erase(entity->GetUUID());
		m_EntityHandleMap.erase(entity->GetHandle());
		m_Registry.destroy(entity->GetHandle());
		delete entity;
	}

	void Scene::DestroyAllEntities()
	{
		for (auto const& [handle, entity] : m_EntityHandleMap)
		{
			OnComponentRemoved(entity, AllComponents{});
			m_EntityUUIDMap.erase(entity->GetUUID());
			m_Registry.destroy(handle);
			delete entity;
		}

		m_EntityHandleMap.clear();
	}

	Entity* Scene::GetEntity(UUID uuid) const
	{
		if (m_EntityUUIDMap.find(uuid) != m_EntityUUIDMap.end())
		{
			return m_EntityUUIDMap.at(uuid);
		}

		return {};
	}

	Entity* Scene::GetEntity(entt::entity entityHandle) const
	{
		if (m_EntityHandleMap.find(entityHandle) != m_EntityHandleMap.end())
		{
			return m_EntityHandleMap.at(entityHandle);
		}

		return {};
	}

	Entity* Scene::GetPrimaryCamera()
	{
		return m_PrimaryCamera;
	}

	void Scene::SetPrimaryCamera(Entity* entity)
	{
		m_PrimaryCamera = entity;
	}

	std::vector<Entity*> Scene::GetCameras()
	{
		auto view = m_Registry.view<CameraComponent>();
		std::vector<Entity*> cameras;
		cameras.reserve(view.size());

		for (auto entity : view)
		{
			cameras.push_back(GetEntity(entity));
		}

		return cameras;
	}

	bool Scene::HasScriptsAttached() const
	{
		int scriptNumber = 0;

		auto scriptView = m_Registry.view<ScriptComponent>();
		for (auto entityID : scriptView)
		{
			Entity* entity = GetEntity(entityID);
			if (entity->GetActiveInHierarchy())
			{
				scriptNumber++;
			}
		}

		return scriptNumber > 0;
	}

	void Scene::DrawSceneForward(const glm::vec3& cameraPosition, bool isEditor, Entity* selectedEntity)
	{
		std::map<float, entt::entity> transparentEntities;
		bool isSelectedEntityTransparent = false;

		std::vector<Entity*> selectedEntities;

		if (selectedEntity)
		{
			selectedEntities = selectedEntity->GetAllChildren();
			selectedEntities.push_back(selectedEntity);
		}

		// Sprites
		auto group = m_Registry.group<TransformComponent>(entt::get<SpriteRendererComponent>);
		for (auto entityHandle : group)
		{
			Entity* entity = GetEntity(entityHandle);
			if (entity->GetActiveInHierarchy())
			{
				auto [transform, sprite] = group.get<TransformComponent, SpriteRendererComponent>(entityHandle);

				if (sprite.Color.a < 1.0f)
				{
					transparentEntities[glm::length(cameraPosition - transform.Translation)] = entityHandle;

					if (selectedEntity != nullptr && std::find(selectedEntities.begin(), selectedEntities.end(), entity) != selectedEntities.end())
					{
						isSelectedEntityTransparent = true;
					}
				}
				else
				{
					if (selectedEntity != nullptr && std::find(selectedEntities.begin(), selectedEntities.end(), entity) != selectedEntities.end())
					{
						continue;
					}

					DrawComponent<SpriteRendererComponent>(entity, GetEntityTransform(entity), sprite);
				}
			}
		}

		if (selectedEntity && !isSelectedEntityTransparent)
		{
			DrawSelectedEntity(selectedEntities);
		}

		// Transparent Sprites
		if (transparentEntities.size())
		{
			//Renderer::NextBatch();

			for (std::map<float, entt::entity>::reverse_iterator it = transparentEntities.rbegin(); it != transparentEntities.rend(); ++it)
			{
				if (isSelectedEntityTransparent && it->second == *selectedEntity)
				{
					DrawSelectedEntity(selectedEntities);
				}
				else
				{
					DrawEntity(GetEntity(it->second));
				}
			}
		}
	}

	void Scene::DrawEntity(Entity* entity)
	{
		if (!entity->GetActiveInHierarchy())
		{
			return;
		}

		glm::mat4 transform = GetEntityTransform(entity);

		if (entity->HasComponent<SpriteRendererComponent>())
		{
			DrawComponent<SpriteRendererComponent>(entity, transform, m_Registry.get<SpriteRendererComponent>(entity->GetHandle()));
		}
		//else if (entity->HasComponent<MeshComponent>())
		//{
		//	DrawComponent<MeshComponent>(entity, transform, m_Registry.get<MeshComponent>(entity->GetHandle()));
		//}
		//else if (entity->HasComponent<LightSourceComponent>())
		//{
		//	DrawComponent<LightSourceComponent>(entity, transform, m_Registry.get<LightSourceComponent>(entity->GetHandle()));
		//}
	}

	void Scene::DrawSelectedEntity(std::vector<Entity*> entities)
	{
		//Renderer::NextBatch();

		for (Entity* entity : entities)
		{
			DrawEntity(entity);
		}

		//RenderCommand::SetStencilMask(0xFF);
		//Renderer::NextBatch();
		//RenderCommand::SetStencilMask(0x00);
	}

	void Scene::DrawSelectedEntityOutline(std::vector<Entity*> entities)
	{
		//Renderer::NextBatch();

		//for (Entity* entity : entities)
		//{
		//	glm::mat4 transform = GetEntityTransform(entity);
		//	glm::vec4 selectionColor = { 0.400f, 0.733f, 0.417f, 1.0f }; // TODO: Link to palette (selection green)
		//
		//	if (entity->HasComponent<MeshComponent>())
		//	{
		//		Renderer::DrawMeshOutline(transform, m_Registry.get<MeshComponent>(entity->GetHandle()), selectionColor, (int)entity->GetHandle());
		//	}

		//	glm::vec3 scale = m_Registry.get<TransformComponent>(entity->GetHandle()).Scale;
		//	float outlineSize = 0.1f;
		//	transform = glm::scale(transform, glm::vec3(1.0f + outlineSize / scale.x, 1.0f + outlineSize / scale.y, 1.0f + outlineSize / scale.z));

		//	if (entity->HasComponent<SpriteRendererComponent>())
		//	{
		//		Renderer::DrawQuad(transform, selectionColor, (int)entity->GetHandle());
		//	}
		//	else if (entity->HasComponent<LightSourceComponent>())
		//	{
		//		Renderer::DrawCircle(transform, selectionColor, 0.1f, 0.0f, (int)entity->GetHandle());
		//	}
		//}

		//RenderCommand::SetStencilFunction(RendererAPI::TestFunction::NotEqual, 1, 0xFF);
		//Renderer::NextBatch();
		//RenderCommand::SetStencilFunction(RendererAPI::TestFunction::Always, 1, 0xFF);
	}

	glm::mat4 Scene::GetEntityTransform(Entity* entity) const
	{
		glm::mat4 transform = m_Registry.get<TransformComponent>(entity->GetHandle()).GetTransform();

		if (entity->GetParentUUID())
		{
			transform = GetEntityTransform(GetEntity(entity->GetParentUUID())) * transform;
		}

		return transform;
	}

	////////////////////////////////////////////////////////////////////////////////////////
	// OnComponentAdded ////////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////

	template<typename T>
	void Scene::OnComponentAdded(Entity* entity, T& component)
	{
	}

	template<>
	void Scene::OnComponentAdded<CameraComponent>(Entity* entity, CameraComponent& component)
	{
		if (m_ViewportWidth > 0 && m_ViewportHeight > 0)
		{
			component.Camera.SetViewportSize(m_ViewportWidth, m_ViewportHeight);
		}
	}

	//template<>
	//void Scene::OnComponentAdded<MeshComponent>(Entity* entity, MeshComponent& component)
	//{
	//	if (component.Mesh == nullptr)
	//	{
	//		component.Mesh = CreateRef<Mesh>();
	//	}
	//}

	//template<>
	//void Scene::OnComponentAdded<MaterialComponent>(Entity* entity, MaterialComponent& component)
	//{
	//	if (component.Material == nullptr)
	//	{
	//		component.Material = CreateRef<Material>();
	//	}
	//}

	template<>
	void Scene::OnComponentAdded<ScriptComponent>(Entity* entity, ScriptComponent& component)
	{
	}

	////////////////////////////////////////////////////////////////////////////////////////
	// OnComponentRemoved //////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////

	template<typename... Component>
	void Scene::OnComponentRemoved(Entity* entity, ComponentGroup<Component...>)
	{
		([&]()
			{
				if (entity->HasComponent<Component>())
				{
					OnComponentRemoved<Component>(entity, entity->GetComponent<Component>());
				}
			}
		(), ...);
	}

	template<typename T>
	void Scene::OnComponentRemoved(Entity* entity, T& component)
	{
	}
	
	template<>
	void Scene::OnComponentRemoved<ScriptComponent>(Entity* entity, ScriptComponent& component)
	{
		DestroyScriptInstance(component);
	}
}