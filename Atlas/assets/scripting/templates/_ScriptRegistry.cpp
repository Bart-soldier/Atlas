#include "AtlasScriptAPI.h"
#include "PlayerController.cpp"
#include <string_view>

#ifdef _WIN32
#define SCRIPT_EXPORT extern "C" __declspec(dllexport)
#define SCRIPT_CALL __cdecl
#else
#define SCRIPT_EXPORT extern "C" __attribute__((visibility("default")))
#define SCRIPT_CALL
#endif

SCRIPT_EXPORT Script* SCRIPT_CALL CreateScript(const char* name)
{
	if (!name)
		return nullptr;

	std::string_view sv(name);
	if (sv == "PlayerController") return new PlayerController();

	return nullptr;
}

SCRIPT_EXPORT void SCRIPT_CALL DestroyScript(Script* script)
{
	delete script;
}