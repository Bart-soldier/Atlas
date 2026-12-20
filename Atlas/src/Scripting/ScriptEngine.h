#pragma once

#include "Atlas/src/Core/Base.h"

#include "Atlas/assets/scripting/templates/AtlasScriptAPI.h"

namespace Atlas
{
	class Scene;

	class ScriptEngine : public IScriptHost
	{
	public:
#ifdef ATLAS_PLATFORM_WINDOWS
		using CreateScriptFn  =       Script*               (__cdecl*)(const char*);
		using DestroyScriptFn =       void                  (__cdecl*)(Script*);
		using ScriptFieldsFn  = const AtlasScriptFieldDesc* (__cdecl*)(const char*, size_t*);
#else
		using CreateScriptFn  =       Script*               (*)(const char*);
		using DestroyScriptFn =       void                  (*)(Script*);
		using ScriptFieldsFn  = const AtlasScriptFieldDesc* (*)(const char*, size_t*);
#endif

		static ScriptEngine& Get();

		// IScriptHost implementation
		AtlasVec3 GetEntityPosition(uint64_t entityID)                     const override;
		void      SetEntityPosition(uint64_t entityID, AtlasVec3 position)       override;
		bool      IsKeyPressed     (AtlasKeyCode keyCode)                  const override;
		void      LogInfo          (const char* message)                   const override;

		static void Init(const std::filesystem::path& scriptsDirectory);
		static bool Build();
		static bool Load();
		static void Unload();

		static bool CreateScriptFile(const std::string& scriptName);

		static void SetRuntimeScene(Scene* scene);

		static CreateScriptFn  GetCreateScriptFn();
		static DestroyScriptFn GetDestroyScriptFn();
		static ScriptFieldsFn  GetScriptFieldsFn();

		static std::vector<std::string> GetAvailableScriptNames(const std::filesystem::path& scriptsDirectory);

	private:
		static void RegenerateScriptRegistry();

	};
}