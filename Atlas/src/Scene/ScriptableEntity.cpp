#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scene/ScriptableEntity.h"

namespace Atlas
{
	void DllScriptWrapper::OnCreate()
	{
		if (m_Script)
		{
			m_Script->Bind(static_cast<uint64_t>(m_Entity->GetUUID()), m_Host);
			m_Script->OnCreate();
		}
	}

	void DllScriptWrapper::OnUpdate(Timestep ts)
	{
		if (m_Script)
		{
			m_Script->OnUpdate(ts.GetSeconds());
		}
	}

	void DllScriptWrapper::OnDestroy()
	{
		if (m_Script)
		{
			m_Script->OnDestroy();
			if (m_DestroyFn)
			{
				m_DestroyFn(m_Script);
			}
			else
			{
				delete m_Script;
			}
			m_Script = nullptr;
		}
	}

	void DllScriptWrapper::SetField(const char* name, const AtlasScriptValue& field)
	{
		if (m_Script)
		{
			m_Script->SetField(name, field);
		}
	}

	void DllScriptWrapper::SetFieldBytes(size_t offset, AtlasFieldType type, const void* data, size_t size)
	{
		if (m_Script)
		{
			m_Script->SetFieldBytes(offset, type, data, size);
		}
	}
}