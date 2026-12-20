#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Core/Timestep.h"
#include "Atlas/src/Scene/Entity.h"

#include "Atlas/assets/scripting/templates/AtlasScriptAPI.h"

namespace Atlas
{
	class ScriptableEntity
	{
	public:
		virtual ~ScriptableEntity() = default;

		template<typename T>
		T& GetComponent()
		{
			return m_Entity->GetComponent<T>();
		}

		virtual void OnCreate ()            {}
		virtual void OnUpdate (Timestep ts) {}
		virtual void OnDestroy()            {}

		virtual void SetField(const char* name, const AtlasScriptValue& field) {}
		virtual void SetFieldBytes(size_t offset, AtlasFieldType type, const void* data, size_t size) {}

	protected:
		Entity* m_Entity = nullptr;

		friend class Scene;
	};

	class DllScriptWrapper : public ScriptableEntity
	{
	public:
		using DestroyDllScriptFn = std::function<void(Script*)>;

		DllScriptWrapper(Script* script, IScriptHost* host, DestroyDllScriptFn destroyFn)
			: m_Script(script)
			, m_Host(host)
			, m_DestroyFn(std::move(destroyFn))
		{
		}

		void OnCreate ()            override;
		void OnUpdate (Timestep ts) override;
		void OnDestroy()            override;

		void SetField(const char* name, const AtlasScriptValue& field) override;
		void SetFieldBytes(size_t offset, AtlasFieldType type, const void* data, size_t size) override;

	private:
		Script*            m_Script = nullptr;
		IScriptHost*       m_Host   = nullptr;
		DestroyDllScriptFn m_DestroyFn;
	};
}