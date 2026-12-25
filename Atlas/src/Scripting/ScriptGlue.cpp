#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scripting/ScriptGlue.h"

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

	void ScriptGlue::RegisterFunctions()
	{
		ATLAS_ADD_INTERNAL_CALL(NativeLog);
	}
}