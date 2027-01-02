#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scripting/ScriptGlue.h"

#include "Atlas/src/Core/KeyCode.h"
#include "Atlas/src/Core/Input.h"
#include "Atlas/src/Scripting/ScriptEngine.h"
#include "Atlas/src/Scene/Scene.h"

#include <mono/metadata/object.h>
#include <mono/metadata/reflection.h>

namespace Atlas
{

#define ATLAS_ADD_INTERNAL_CALL(Name) mono_add_internal_call("Atlas.InternalCalls::" #Name, Name)

	static std::unordered_map<MonoType*, std::function<bool(Entity*)>> s_EntityHasComponentFuncs;

	inline void NativeLog(MonoString* text, int parameter)
	{
		char* cString = mono_string_to_utf8(text);
		std::string string(cString);
		mono_free(cString);

		std::cout << string << ", " << parameter << std::endl;
	}

	inline MonoObject* GetScriptInstance(UUID entityID)
	{
		return ScriptEngine::GetManagedInstance(entityID);
	}

	inline bool Entity_HasComponent(UUID entityID, MonoReflectionType* componentType)
	{
		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(entityID);
		ATLAS_CORE_ASSERT(entity);

		MonoType* managedType = mono_reflection_type_get_type(componentType);
		ATLAS_CORE_ASSERT(s_EntityHasComponentFuncs.find(managedType) != s_EntityHasComponentFuncs.end());
		return s_EntityHasComponentFuncs.at(managedType)(entity);
	}

	inline uint64_t Entity_FindEntityByName(MonoString* name)
	{
		char* nameCStr = mono_string_to_utf8(name);

		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(nameCStr);

		mono_free(nameCStr);

		if (!entity)
		{
			return UUID::Null;
		}

		return entity->GetUUID();
	}

	inline void TransformComponent_GetTranslation(UUID entityID, glm::vec3* outTranslation)
	{
		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(entityID);
		ATLAS_CORE_ASSERT(entity);

		*outTranslation = entity->GetComponent<TransformComponent>().Translation;
	}

	inline void TransformComponent_SetTranslation(UUID entityID, glm::vec3* translation)
	{
		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(entityID);
		ATLAS_CORE_ASSERT(entity);

		entity->GetComponent<TransformComponent>().Translation = *translation;
	}

	inline void SpriteRendererComponent_GetAnimated(UUID entityID, bool* outAnimated)
	{
		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(entityID);
		ATLAS_CORE_ASSERT(entity);

		*outAnimated = entity->GetComponent<SpriteRendererComponent>().Animated;
	}

	inline void SpriteRendererComponent_SetAnimated(UUID entityID, bool* animated)
	{
		Scene* scene = ScriptEngine::GetSceneContext();
		ATLAS_CORE_ASSERT(scene);
		Entity* entity = scene->GetEntity(entityID);
		ATLAS_CORE_ASSERT(entity);

		entity->GetComponent<SpriteRendererComponent>().Animated = *animated;
	}

	inline bool Input_IsKeyDown(KeyCode keyCode)
	{
		return Input::IsKeyPressed(keyCode);
	}

	template<typename... Component>
	static void RegisterComponent()
	{
		([]()
		{
			std::string_view typeName        = typeid(Component).name();
			size_t           position        = typeName.find_last_of(':');
			std::string_view structName      = typeName.substr(position + 1);
			std::string      managedTypeName = fmt::format("Atlas.{}", structName);

			MonoType* managedType = mono_reflection_type_from_name(managedTypeName.data(), ScriptEngine::GetCoreAssemblyImage());
			if (!managedType)
			{
				ATLAS_CORE_ERROR("Could not find component type {}", managedTypeName);
				// Should assert?
				return;
			}

			s_EntityHasComponentFuncs[managedType] = [](Entity* entity) { return entity->HasComponent<Component>(); };
		}(), ...);
	}

	template<typename... Component>
	static void RegisterComponent(ComponentGroup<Component...>)
	{
		RegisterComponent<Component...>();
	}

	void ScriptGlue::RegisterComponents()
	{
		s_EntityHasComponentFuncs.clear();
		RegisterComponent(AllComponents{});
	}

	void ScriptGlue::RegisterFunctions()
	{
		ATLAS_ADD_INTERNAL_CALL(NativeLog);
		ATLAS_ADD_INTERNAL_CALL(GetScriptInstance);

		ATLAS_ADD_INTERNAL_CALL(Entity_HasComponent);
		ATLAS_ADD_INTERNAL_CALL(Entity_FindEntityByName);

		ATLAS_ADD_INTERNAL_CALL(TransformComponent_GetTranslation);
		ATLAS_ADD_INTERNAL_CALL(TransformComponent_SetTranslation);

		ATLAS_ADD_INTERNAL_CALL(SpriteRendererComponent_GetAnimated);
		ATLAS_ADD_INTERNAL_CALL(SpriteRendererComponent_SetAnimated);

		ATLAS_ADD_INTERNAL_CALL(Input_IsKeyDown);
	}
}