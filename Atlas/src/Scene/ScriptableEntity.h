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
			return m_Entity.GetComponent<T>();
		}

		virtual void OnCreate ()            {}
		virtual void OnUpdate (Timestep ts) {}
		virtual void OnDestroy()            {}

	protected:
		Entity* m_Entity;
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

	private:
		Script*            m_Script = nullptr;
		IScriptHost*       m_Host   = nullptr;
		DestroyDllScriptFn m_DestroyFn;
	};
}