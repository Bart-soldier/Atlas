#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Atlas/src/Scripting/ScriptGlue.h"

#include <mono/jit/jit.h>
#include <mono/metadata/assembly.h>
#include <mono/metadata/tabledefs.h>

namespace Atlas
{
	static std::unordered_map<std::string, ScriptFieldType> s_ScriptFieldTypeMap =
	{
		{ "System.Single",           ScriptFieldType::Float  },
		{ "System.Double",           ScriptFieldType::Double },
		{ "System.Boolean",          ScriptFieldType::Bool   },
		{ "System.Char",             ScriptFieldType::Char   },
		{ "System.Int16",            ScriptFieldType::Short  },
		{ "System.Int32",            ScriptFieldType::Int    },
		{ "System.Int64",            ScriptFieldType::Long   },
		{ "System.Byte",             ScriptFieldType::Byte   },
		{ "System.UInt16",           ScriptFieldType::UShort },
		{ "System.UInt32",           ScriptFieldType::UInt   },
		{ "System.UInt64",           ScriptFieldType::ULong  },

		{ "System.Numerics.Vector2", ScriptFieldType::Vector2},
		{ "System.Numerics.Vector3", ScriptFieldType::Vector3},
		{ "System.Numerics.Vector4", ScriptFieldType::Vector4},

		{ "Atlas.Entity",            ScriptFieldType::Entity }
	};

	namespace Utils
	{
		// TODO: Move to general file utils
		inline char* ReadBytes(const std::filesystem::path& filepath, uint32_t* outSize)
		{
			std::ifstream stream(filepath, std::ios::binary | std::ios::ate);

			if (!stream)
			{
				return nullptr;
			}

			std::streampos end = stream.tellg();
			stream.seekg(0, std::ios::beg);
			uint32_t size = end - stream.tellg();

			if (size == 0)
			{
				return nullptr;
			}

			char* buffer = new char[size];
			stream.read((char*)buffer, size);
			stream.close();

			*outSize = size;
			return buffer;
		}

		ScriptFieldType MonoTypeToScriptFieldType(MonoType* monoType)
		{
			std::string typeName = mono_type_get_name(monoType);

			auto it = s_ScriptFieldTypeMap.find(typeName);

			if (it == s_ScriptFieldTypeMap.end())
			{
				ATLAS_CORE_ERROR("MonoType {0} not supported.", typeName);
				return ScriptFieldType::None;
			}
			return it->second;
		}

		const char* ScriptFieldTypeToString(ScriptFieldType type)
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
	}

	struct ScriptEngineData
	{
		MonoDomain* RootDomain = nullptr;
		MonoDomain* AppDomain  = nullptr;

		MonoAssembly* CoreAssembly      = nullptr;
		MonoImage*    CoreAssemblyImage = nullptr;

		MonoAssembly* AppAssembly      = nullptr;
		MonoImage*    AppAssemblyImage = nullptr;

		ScriptClass EntityClass;

		std::unordered_map<std::string, std::shared_ptr<ScriptClass>>    EntityClasses;
		std::unordered_map<UUID,        std::shared_ptr<ScriptInstance>> EntityInstances;

		std::unordered_map<UUID, ScriptFieldMap> EntityScriptFields;

		Scene* SceneContext = nullptr;
	};

	static ScriptEngineData* s_Data = nullptr;

	void ScriptEngine::Init()
	{
		s_Data = new ScriptEngineData();

		InitMono();
		LoadAssembly("Scripts/Atlas-ScriptCore.dll");
		// TODO: Point this at the active project's compiled DLL (e.g., Project::GetActive()->GetAssetDirectory() / "Scripts/Binaries/...")
		LoadAppAssembly("Scripts/ExampleProject.dll");

		LoadAssemblyClasses();

		ScriptGlue::RegisterComponents();
		ScriptGlue::RegisterFunctions();

		s_Data->EntityClass = ScriptClass("Atlas", "Entity", true);
		//MonoObject* instance = s_Data->EntityClass.Instantiate();

		//MonoMethod* printMessageFunc = s_Data->EntityClass.GetMethod("PrintMessage", 0);
		//s_Data->EntityClass.InvokeMethod(instance, printMessageFunc, nullptr);

		//MonoString* monoString = mono_string_new(s_Data->AppDomain, "Hello World from C++!");
		//void* stringParam = monoString;

		//MonoMethod* printCustomMessageFunc = s_Data->EntityClass.GetMethod("PrintCustomMessage", 1);
		//s_Data->EntityClass.InvokeMethod(instance, printCustomMessageFunc, &stringParam);
	}

	void ScriptEngine::Shutdown()
	{
		ShutdownMono();
		delete s_Data;
		s_Data = nullptr;
	}

	void ScriptEngine::InitMono()
	{
		std::filesystem::path monoDir;

		mono_set_assemblies_path("mono/lib/4.5");

		MonoDomain* rootDomain = mono_jit_init("AtlasJITRuntime");
		ATLAS_CORE_ASSERT(rootDomain);

		s_Data->RootDomain = rootDomain;
	}

	void ScriptEngine::ShutdownMono()
	{
		if (!s_Data)
		{
			return;
		}

		if (s_Data->AppDomain)
		{
			if (s_Data->RootDomain)
			{
				mono_domain_set(s_Data->RootDomain, false);
			}

			mono_domain_unload(s_Data->AppDomain);
			s_Data->AppDomain = nullptr;
		}

		if (s_Data->RootDomain)
		{
			mono_jit_cleanup(s_Data->RootDomain);
			s_Data->RootDomain = nullptr;
		}

		s_Data->CoreAssembly      = nullptr;
		s_Data->CoreAssemblyImage = nullptr;
		s_Data->AppAssembly       = nullptr;
		s_Data->AppAssemblyImage  = nullptr;
	}

	void ScriptEngine::LoadAssembly(const std::filesystem::path& filepath)
	{
		char domainName[] = "AtlasScriptRuntime";
		s_Data->AppDomain = mono_domain_create_appdomain(domainName, nullptr);
		mono_domain_set(s_Data->AppDomain, true);

		s_Data->CoreAssembly = LoadMonoAssembly(filepath);
		if (!s_Data->CoreAssembly)
		{
			ATLAS_CORE_ERROR("Failed to load core assembly: {}", filepath.string());
			return;
		}

		s_Data->CoreAssemblyImage = mono_assembly_get_image(s_Data->CoreAssembly);
	}

	void ScriptEngine::LoadAppAssembly(const std::filesystem::path& filepath)
	{
		s_Data->AppAssembly = LoadMonoAssembly(filepath);
		if (!s_Data->AppAssembly)
		{
			ATLAS_CORE_ERROR("Failed to load app assembly: {}", filepath.string());
			return;
		}

		s_Data->AppAssemblyImage = mono_assembly_get_image(s_Data->AppAssembly);
	}

	MonoAssembly* ScriptEngine::LoadMonoAssembly(const std::filesystem::path& assemblyPath)
	{
		uint32_t fileSize = 0;
		char* fileData = Utils::ReadBytes(assemblyPath, &fileSize);

		MonoImageOpenStatus status;
		MonoImage* image = mono_image_open_from_data_full(fileData, fileSize, 1, &status, 0);

		if (status != MONO_IMAGE_OK)
		{
			const char* errorMessage = mono_image_strerror(status);
			return nullptr;
		}

		MonoAssembly* assembly = mono_assembly_load_from_full(image, assemblyPath.string().c_str(), &status, 0);
		mono_image_close(image);

		delete[] fileData;

		return assembly;
	}

	void ScriptEngine::PrintAssemblyTypes(MonoAssembly* assembly)
	{
		MonoImage* image = mono_assembly_get_image(assembly);
		const MonoTableInfo* typeDefinitionsTable = mono_image_get_table_info(image, MONO_TABLE_TYPEDEF);
		int32_t numTypes = mono_table_info_get_rows(typeDefinitionsTable);

		for (int32_t i = 0; i < numTypes; i++)
		{
			uint32_t cols[MONO_TYPEDEF_SIZE];
			mono_metadata_decode_row(typeDefinitionsTable, i, cols, MONO_TYPEDEF_SIZE);

			const char* nameSpace = mono_metadata_string_heap(image, cols[MONO_TYPEDEF_NAMESPACE]);
			const char* name      = mono_metadata_string_heap(image, cols[MONO_TYPEDEF_NAME]);

			ATLAS_CORE_TRACE("{}.{}", nameSpace, name);
		}
	}

	MonoObject* ScriptEngine::InstantiateClass(MonoClass* monoClass)
	{
		MonoObject* instance = mono_object_new(s_Data->AppDomain, monoClass);
		mono_runtime_object_init(instance);
		return instance;
	}

	void ScriptEngine::LoadAssemblyClasses()
	{
		s_Data->EntityClasses.clear();

		if (!s_Data->AppAssemblyImage || !s_Data->CoreAssemblyImage)
		{
			ATLAS_CORE_ERROR("Assembly was not found.");
			return;
		}

		const MonoTableInfo* typeDefinitionsTable = mono_image_get_table_info(s_Data->AppAssemblyImage, MONO_TABLE_TYPEDEF);
		int32_t numTypes = mono_table_info_get_rows(typeDefinitionsTable);

		MonoClass* entityClass = mono_class_from_name(s_Data->CoreAssemblyImage, "Atlas", "Entity");

		for (int32_t i = 0; i < numTypes; i++)
		{
			uint32_t cols[MONO_TYPEDEF_SIZE];
			mono_metadata_decode_row(typeDefinitionsTable, i, cols, MONO_TYPEDEF_SIZE);

			const char* nameSpace = mono_metadata_string_heap(s_Data->AppAssemblyImage, cols[MONO_TYPEDEF_NAMESPACE]);
			const char* className      = mono_metadata_string_heap(s_Data->AppAssemblyImage, cols[MONO_TYPEDEF_NAME]);

			std::string fullName;
			if (strlen(nameSpace) != 0)
			{
				fullName = fmt::format("{}.{}", nameSpace, className);
			}
			else
			{
				fullName = className;
			}

			MonoClass* monoClass = mono_class_from_name(s_Data->AppAssemblyImage, nameSpace, className);

			if (!monoClass || monoClass == entityClass)
			{
				continue;
			}

			if (!mono_class_is_subclass_of(monoClass, entityClass, false))
			{
				continue;
			}

			std::shared_ptr<ScriptClass> scriptClass = std::make_shared<ScriptClass>(nameSpace, className);
			s_Data->EntityClasses[fullName] = scriptClass;

			int numFields = mono_class_num_fields(monoClass);

			ATLAS_CORE_WARN("{} fields:", className);
			void* iterator = nullptr;
			while (MonoClassField* field = mono_class_get_fields(monoClass, &iterator))
			{
				const char* fieldName = mono_field_get_name(field);
				uint32_t fieldFlags = mono_field_get_flags(field);
				if (fieldFlags & FIELD_ATTRIBUTE_PUBLIC)
				{
					MonoType* monoType = mono_field_get_type(field);
					ScriptFieldType fieldType = Utils::MonoTypeToScriptFieldType(monoType);

					ATLAS_CORE_WARN("  {} ({})", fieldName, Utils::ScriptFieldTypeToString(fieldType));

					scriptClass->m_Fields[fieldName] = { fieldType, fieldName, field };
				}
			}
		}
	}

	void ScriptEngine::OnRuntimeStart(Scene* scene)
	{
		s_Data->SceneContext = scene;
	}

	void ScriptEngine::OnRuntimeStop()
	{
		s_Data->SceneContext = nullptr;
		s_Data->EntityInstances.clear();
	}

	bool ScriptEngine::EntityClassExists(const std::string& fullClassName)
	{
		return s_Data->EntityClasses.find(fullClassName) != s_Data->EntityClasses.end();
	}

	void ScriptEngine::OnCreateEntity(Entity* entity)
	{
		const auto& scriptComponent = entity->GetComponent<ScriptComponent>();

		if (ScriptEngine::EntityClassExists(scriptComponent.ClassName))
		{
			const UUID& entityID = entity->GetUUID();

			std::shared_ptr<ScriptInstance> instance = std::make_shared<ScriptInstance>(s_Data->EntityClasses[scriptComponent.ClassName], entity);
			s_Data->EntityInstances[entity->GetUUID()] = instance;

			auto it = s_Data->EntityScriptFields.find(entityID);

			if (it != s_Data->EntityScriptFields.end())
			{
				for (const auto& [fieldName, fieldInstance] : it->second)
				{
					instance->SetFieldValue(fieldName, fieldInstance.m_Buffer);
				}
			}

			instance->InvokeOnCreate();
		}
	}

	void ScriptEngine::OnUpdateEntity(Entity* entity, Timestep ts)
	{
		ATLAS_CORE_ASSERT(s_Data->EntityInstances.find(entity->GetUUID()) != s_Data->EntityInstances.end());

		std::shared_ptr<ScriptInstance> instance = s_Data->EntityInstances[entity->GetUUID()];

		if (instance)
		{
			instance->InvokeOnUpdate(ts);
		}
	}

	Scene* ScriptEngine::GetSceneContext()
	{
		return s_Data->SceneContext;
	}

	std::shared_ptr<ScriptClass> ScriptEngine::GetEntityClass(const std::string& name)
	{
		auto it = s_Data->EntityClasses.find(name);

		if (it == s_Data->EntityClasses.end())
		{
			ATLAS_CORE_WARN("Entity class {0} not found.", name);
			return nullptr;
		}

		return it->second;
	}

	const std::unordered_map<std::string, std::shared_ptr<ScriptClass>>& ScriptEngine::GetEntityClasses()
	{
		return s_Data->EntityClasses;
	}

	std::shared_ptr<ScriptInstance> ScriptEngine::GetEntityScriptInstance(const UUID& entityID)
	{
		auto it = s_Data->EntityInstances.find(entityID);

		if (it == s_Data->EntityInstances.end())
		{
			//ATLAS_CORE_WARN("Entity {0} does not have a script instance.", (uint64_t)entityID);
			return nullptr;
		}

		return it->second;
	}

	ScriptFieldMap& ScriptEngine::GetScriptFieldMap(const UUID& entityID)
	{
		return s_Data->EntityScriptFields[entityID];
	}

	MonoImage* ScriptEngine::GetCoreAssemblyImage()
	{
		return s_Data->CoreAssemblyImage;
	}

	MonoImage* ScriptEngine::GetAppAssemblyImage()
	{
		return s_Data->AppAssemblyImage;
	}

	ScriptClass::ScriptClass(const std::string& classNamespace, const std::string& className, bool isCore)
		: m_ClassNamespace(classNamespace), m_ClassName(className)
	{
		MonoImage* image = isCore ? s_Data->CoreAssemblyImage : s_Data->AppAssemblyImage;
		m_MonoClass = mono_class_from_name(image, classNamespace.c_str(), className.c_str());
	}

	MonoObject* ScriptClass::Instantiate()
	{
		return ScriptEngine::InstantiateClass(m_MonoClass);
	}

	MonoMethod* ScriptClass::GetMethod(const std::string& name, int parameterCount)
	{
		return mono_class_get_method_from_name(m_MonoClass, name.c_str(), parameterCount);
	}

	MonoObject* ScriptClass::InvokeMethod(MonoObject* instance, MonoMethod* method, void** params)
	{
		return mono_runtime_invoke(method, instance, params, nullptr);
	}

	ScriptInstance::ScriptInstance(std::shared_ptr<ScriptClass> scriptClass, Entity* entity)
		: m_ScriptClass(scriptClass)
	{
		m_Instance = m_ScriptClass->Instantiate();

		m_Constructor    = s_Data->EntityClass.GetMethod(".ctor",    1);
		m_OnCreateMethod = m_ScriptClass->     GetMethod("OnCreate", 0);
		m_OnUpdateMethod = m_ScriptClass->     GetMethod("OnUpdate", 1);

		UUID entityID = entity->GetUUID();
		void* param = &entityID;
		m_ScriptClass->InvokeMethod(m_Instance, m_Constructor, &param);
	}

	void ScriptInstance::InvokeOnCreate()
	{
		if (m_OnCreateMethod)
		{
			m_ScriptClass->InvokeMethod(m_Instance, m_OnCreateMethod);
		}
	}

	void ScriptInstance::InvokeOnUpdate(float ts)
	{
		if (m_OnUpdateMethod)
		{
			void* param = &ts;
			m_ScriptClass->InvokeMethod(m_Instance, m_OnUpdateMethod, &param);
		}
	}
}