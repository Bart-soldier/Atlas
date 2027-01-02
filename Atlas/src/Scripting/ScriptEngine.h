#pragma once

#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Scene/Scene.h"

#include <mono/metadata/object.h>

namespace Atlas
{
	enum class ScriptFieldType
	{
		None = 0,
		Float,
		Double,
		Bool,
		Char,
		Short,
		Int,
		Long,
		Byte,
		UShort,
		UInt,
		ULong,

		Vector2,
		Vector3,
		Vector4,

		Entity
	};

	inline static constexpr int s_MaxScriptFieldTypeSize = 16;

	namespace Utils
	{
		inline const char* ScriptFieldTypeToString(ScriptFieldType type)
		{
			switch (type)
			{
			case ScriptFieldType::Float:   return "Float";
			case ScriptFieldType::Double:  return "Double";
			case ScriptFieldType::Bool:    return "Bool";
			case ScriptFieldType::Char:    return "Char";
			case ScriptFieldType::Short:   return "Short";
			case ScriptFieldType::Int:     return "Int";
			case ScriptFieldType::Long:    return "Double";
			case ScriptFieldType::Byte:    return "Byte";
			case ScriptFieldType::UShort:  return "UShort";
			case ScriptFieldType::UInt:    return "UInt";
			case ScriptFieldType::ULong:   return "UDouble";

			case ScriptFieldType::Vector2: return "Vector2";
			case ScriptFieldType::Vector3: return "Vector3";
			case ScriptFieldType::Vector4: return "Vector4";

			case ScriptFieldType::Entity:  return "Entity";
			}

			ATLAS_CORE_ERROR("ScriptFieldType {0} not supported.", (int)type);
			return "<Invalid>";
		}

		inline ScriptFieldType ScriptFieldTypeFromString(std::string_view fieldType)
		{
			if("Float"   == fieldType) return ScriptFieldType::Float;
			if("Double"  == fieldType) return ScriptFieldType::Double;
			if("Bool"    == fieldType) return ScriptFieldType::Bool;
			if("Char"    == fieldType) return ScriptFieldType::Char;
			if("Short"   == fieldType) return ScriptFieldType::Short;
			if("Int"     == fieldType) return ScriptFieldType::Int;
			if("Double"  == fieldType) return ScriptFieldType::Long;
			if("Byte"    == fieldType) return ScriptFieldType::Byte;
			if("UShort"  == fieldType) return ScriptFieldType::UShort;
			if("UInt"    == fieldType) return ScriptFieldType::UInt;
			if("UDouble" == fieldType) return ScriptFieldType::ULong;

			if("Vector2" == fieldType) return ScriptFieldType::Vector2;
			if("Vector3" == fieldType) return ScriptFieldType::Vector3;
			if("Vector4" == fieldType) return ScriptFieldType::Vector4;

			if("Entity"  == fieldType) return ScriptFieldType::Entity;

			ATLAS_CORE_ERROR("ScriptFieldType {0} not supported.", fieldType);
			return ScriptFieldType::None;
		}
	}

	struct ScriptField
	{
		ScriptFieldType Type;
		std::string     Name;
		MonoClassField* ClassField = nullptr;
	};

	struct ScriptFieldInstance
	{
		ScriptField Field;

		ScriptFieldInstance()
		{
			memset(m_Buffer, 0, sizeof(m_Buffer));
		}

		template<typename T>
		T GetValue()
		{
			static_assert(sizeof(T) <= s_MaxScriptFieldTypeSize, "The size of the type requested is greater than the allocated buffer.");
			return *(T*)m_Buffer;
		}

		template<typename T>
		void SetValue(const T& value)
		{
			static_assert(sizeof(T) <= s_MaxScriptFieldTypeSize, "The size of the type given is greater than the allocated buffer.");
			memcpy(m_Buffer, const_cast<T*>(&value), sizeof(T));
		}

	private:
		uint8_t m_Buffer[s_MaxScriptFieldTypeSize];

		friend class ScriptEngine;
	};

	using ScriptFieldMap = std::unordered_map<std::string, ScriptFieldInstance>;

	class ScriptClass
	{
	public:
		ScriptClass() = default;

		ScriptClass(const std::string& classNamespace, const std::string& className, bool isCore = false);

		MonoObject* Instantiate();
		MonoMethod* GetMethod(const std::string& name, int parameterCount);
		MonoObject* InvokeMethod(MonoObject* instance, MonoMethod* method, void** params = nullptr);

		const std::unordered_map<std::string, ScriptField>& GetFields() { return m_Fields; }

	private:
		std::string m_ClassNamespace;
		std::string m_ClassName;

		std::unordered_map<std::string, ScriptField> m_Fields;

		MonoClass* m_MonoClass = nullptr;

		friend class ScriptEngine;
	};

	class ScriptInstance
	{
	public:
		ScriptInstance(std::shared_ptr<ScriptClass> scriptClass, Entity* entity);

		void InvokeOnCreate();
		void InvokeOnUpdate(float ts);

		const std::shared_ptr<ScriptClass>& GetScriptClass() { return m_ScriptClass; }

		template<typename T>
		T GetFieldValue(const std::string& name)
		{
			static_assert(sizeof(T) <= s_MaxScriptFieldTypeSize, "The size of the type requested is greater than the allocated buffer.");

			const auto& fields = m_ScriptClass->GetFields();

			auto it = fields.find(name);
			if (it == fields.end())
			{
				ATLAS_CORE_WARN("GetFieldValue: Field {0} was not found.", name);
				return T();
			}
			const ScriptField& field = it->second;

			mono_field_get_value(m_Instance, field.ClassField, s_FieldValueBuffer);
			return *(T*)s_FieldValueBuffer;
		}

		template<typename T>
		void SetFieldValue(const std::string& name, const T& value)
		{
			static_assert(sizeof(T) <= s_MaxScriptFieldTypeSize, "The size of the type given is greater than the allocated buffer.");

			const auto& fields = m_ScriptClass->GetFields();

			auto it = fields.find(name);
			if (it == fields.end())
			{
				ATLAS_CORE_WARN("SetFieldValue: Field {0} was not found.", name);
				return;
			}
			const ScriptField& field = it->second;

			mono_field_set_value(m_Instance, field.ClassField, const_cast<T*>(&value));
		}

		MonoObject* GetManagedObject() { return m_Instance; }

	private:
		std::shared_ptr<ScriptClass> m_ScriptClass;

		MonoObject* m_Instance       = nullptr;
		MonoMethod* m_Constructor    = nullptr;
		MonoMethod* m_OnCreateMethod = nullptr;
		MonoMethod* m_OnUpdateMethod = nullptr;

		inline static char s_FieldValueBuffer[s_MaxScriptFieldTypeSize];
	};

	class ScriptEngine
	{
	public:
		static void Init();
		static void Shutdown();

		static void OnRuntimeStart(Scene* scene);
		static void OnRuntimeStop();

		static bool EntityClassExists(const std::string& fullClassName);
		static void OnCreateEntity(Entity* entity);
		static void OnUpdateEntity(Entity* entity, Timestep ts);

		static Scene* GetSceneContext();
		static std::shared_ptr<ScriptClass> GetEntityClass(const std::string& name);
		static const std::unordered_map<std::string, std::shared_ptr<ScriptClass>>& GetEntityClasses();
		static std::shared_ptr<ScriptInstance> GetEntityScriptInstance(const UUID& entityID);
		static ScriptFieldMap& GetScriptFieldMap(const UUID& entityID);

		static MonoImage* GetCoreAssemblyImage();
		static MonoImage* GetAppAssemblyImage();

		static MonoObject* GetManagedInstance(const UUID& entityID);

		static bool ReloadAppAssembly();

	private:
		static bool InitMono();
		static void ShutdownMono();
		static void UnloadAppDomain();
		static bool LoadAssembly(const std::filesystem::path& filepath);
		static bool LoadAppAssembly(const std::filesystem::path& filepath);

		static MonoAssembly* LoadMonoAssembly(const std::filesystem::path& filepath);
		static void PrintAssemblyTypes(MonoAssembly* assembly);

		static MonoObject* InstantiateClass(MonoClass* monoClass);
		static void LoadAssemblyClasses();

		static bool BuildScripts();

		friend class ScriptClass;
		friend class ScriptGlue;
	};
}