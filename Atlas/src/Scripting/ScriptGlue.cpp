#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scripting/ScriptGlue.h"

#include "Atlas/src/Core/KeyCode.h"
#include "Atlas/src/Core/Input.h"
#include "Atlas/src/Scripting/ScriptEngine.h"
#include "Atlas/src/Scene/Scene.h"

#include <mono/metadata/object.h>

namespace Atlas
{

#define ATLAS_ADD_INTERNAL_CALL(Name) mono_add_internal_call("Atlas.InternalCalls::" #Name, Name)

	inline void NativeLog(MonoString* text, int parameter)
	{
		char* cString = mono_string_to_utf8(text);
		std::string string(cString);
		mono_free(cString);

		std::cout << string << ", " << parameter << std::endl;
	}

	inline void Entity_GetTranslation(UUID entityID, glm::vec3* outTranslation)
	{
		Scene*  scene  = ScriptEngine::GetSceneContext();
		Entity* entity = scene->GetEntity(entityID);

		*outTranslation = entity->GetComponent<TransformComponent>().Translation;
	}

	inline void Entity_SetTranslation(UUID entityID, glm::vec3* translation)
	{
		Scene*  scene  = ScriptEngine::GetSceneContext();
		Entity* entity = scene->GetEntity(entityID);

		entity->GetComponent<TransformComponent>().Translation = *translation;
	}

	inline bool Input_IsKeyDown(KeyCode keyCode)
	{
		return Input::IsKeyPressed(keyCode);
	}

	void ScriptGlue::RegisterFunctions()
	{
		ATLAS_ADD_INTERNAL_CALL(NativeLog);

		ATLAS_ADD_INTERNAL_CALL(Entity_GetTranslation);
		ATLAS_ADD_INTERNAL_CALL(Entity_SetTranslation);

		ATLAS_ADD_INTERNAL_CALL(Input_IsKeyDown);
	}
}