#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Atlas/src/Project/Project.h"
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

		inline std::wstring QuoteWindowsArgument(const std::wstring& argument)
		{
			std::wstring quoted = L"\"";
			size_t backslashCount = 0;

			for (wchar_t character : argument)
			{
				if (character == L'\\')
				{
					++backslashCount;
				}
				else if (character == L'\"')
				{
					quoted.append(backslashCount * 2 + 1, L'\\');
					quoted += character;
					backslashCount = 0;
				}
				else
				{
					quoted.append(backslashCount, L'\\');
					quoted += character;
					backslashCount = 0;
				}
			}

			quoted.append(backslashCount * 2, L'\\');
			quoted += L'\"';
			return quoted;
		}

		inline bool RunDotnetBuild(const std::filesystem::path& projectPath, const std::filesystem::path& coreAssemblyPath)
		{
			SECURITY_ATTRIBUTES securityAttributes = { sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
			HANDLE outputRead = nullptr;
			HANDLE outputWrite = nullptr;
			HANDLE standardInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
				&securityAttributes, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

			if (standardInput == INVALID_HANDLE_VALUE || !CreatePipe(&outputRead, &outputWrite, &securityAttributes, 0))
			{
				DWORD error = GetLastError();
				if (standardInput != INVALID_HANDLE_VALUE)
					CloseHandle(standardInput);
				ATLAS_CORE_ERROR("Failed to prepare the C# build process (Win32 error {}).", error);
				return false;
			}

			if (!SetHandleInformation(outputRead, HANDLE_FLAG_INHERIT, 0))
			{
				DWORD error = GetLastError();
				CloseHandle(outputRead);
				CloseHandle(outputWrite);
				CloseHandle(standardInput);
				ATLAS_CORE_ERROR("Failed to prepare C# build output capture (Win32 error {}).", error);
				return false;
			}

			std::wstring configuration =
			#ifdef _DEBUG
				L"Debug";
			#else
				L"Release";
			#endif

			std::vector<std::wstring> arguments =
			{
				L"dotnet",
				L"build",
				projectPath.wstring(),
				L"--configuration",
				configuration,
				L"--nologo",
				L"-p:AtlasScriptCoreDll=" + coreAssemblyPath.wstring()
			};

			std::wstring commandLine;
			for (const std::wstring& argument : arguments)
			{
				if (!commandLine.empty())
					commandLine += L' ';
				commandLine += QuoteWindowsArgument(argument);
			}
			std::vector<wchar_t> mutableCommandLine(commandLine.begin(), commandLine.end());
			mutableCommandLine.push_back(L'\0');

			STARTUPINFOW startupInfo = {};
			startupInfo.cb         = sizeof(STARTUPINFOW);
			startupInfo.dwFlags    = STARTF_USESTDHANDLES;
			startupInfo.hStdInput  = standardInput;
			startupInfo.hStdOutput = outputWrite;
			startupInfo.hStdError  = outputWrite;

			PROCESS_INFORMATION processInfo = {};
			std::wstring workingDirectory = projectPath.parent_path().wstring();
			BOOL started = CreateProcessW(nullptr, mutableCommandLine.data(), nullptr, nullptr, TRUE,
				CREATE_NO_WINDOW, nullptr, workingDirectory.c_str(), &startupInfo, &processInfo);

			CloseHandle(outputWrite);
			CloseHandle(standardInput);

			if (!started)
			{
				DWORD error = GetLastError();
				CloseHandle(outputRead);
				ATLAS_CORE_ERROR("Failed to start dotnet build for '{}.csproj' (Win32 error {}).", projectPath.stem().string(), error);
				return false;
			}

			CloseHandle(processInfo.hThread);
			std::string buildOutput;
			char buffer[4096];
			DWORD bytesRead = 0;
			DWORD readError = ERROR_SUCCESS;
			while (true)
			{
				if (!ReadFile(outputRead, buffer, sizeof(buffer), &bytesRead, nullptr))
				{
					DWORD error = GetLastError();
					if (error != ERROR_BROKEN_PIPE)
						readError = error;
					break;
				}

				if (bytesRead == 0)
					break;
				buildOutput.append(buffer, bytesRead);
			}
			CloseHandle(outputRead);

			DWORD waitResult   = WaitForSingleObject(processInfo.hProcess, INFINITE);
			DWORD exitCode     = 0;
			BOOL  gotExitCode  = waitResult == WAIT_OBJECT_0 && GetExitCodeProcess(processInfo.hProcess, &exitCode);
			DWORD processError = gotExitCode ? ERROR_SUCCESS : GetLastError();
			CloseHandle(processInfo.hProcess);

			if (readError != ERROR_SUCCESS)
			{
				ATLAS_CORE_ERROR("Failed to read C# build output (Win32 error {}).", readError);
				return false;
			}

			if (!gotExitCode || exitCode != 0)
			{
				ATLAS_CORE_ERROR("C# build failed for '{}.csproj' (exit code {}, Win32 error {}).\n{}",
					projectPath.stem().string(), gotExitCode ? exitCode : 0, processError, buildOutput);
				return false;
			}

			ATLAS_CORE_INFO("Built C# scripts for project '{}'.", projectPath.stem().string());
			return true;
		}
	}

	struct ScriptEngineData
	{
		MonoDomain* RootDomain = nullptr;
		MonoDomain* AppDomain  = nullptr;

		std::filesystem::path CoreAssemblyPath;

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
		s_Data->CoreAssemblyPath = FileHelpers::GetExecutableDirectory() / "Scripts" / "Atlas-ScriptCore.dll";

		if (!InitMono() || !LoadAssembly(s_Data->CoreAssemblyPath))
		{
			return;
		}

		ScriptGlue::RegisterComponents();
		ScriptGlue::RegisterFunctions();

		s_Data->EntityClass = ScriptClass("Atlas", "Entity", true);
	}

	void ScriptEngine::Shutdown()
	{
		ShutdownMono();
		delete s_Data;
		s_Data = nullptr;
	}

	bool ScriptEngine::InitMono()
	{
		const std::filesystem::path executableDirectory = FileHelpers::GetExecutableDirectory();
		if (executableDirectory.empty())
			return false;

		const std::string monoAssembliesPath = (executableDirectory / "mono" / "lib" / "4.5").string();
		mono_set_assemblies_path(monoAssembliesPath.c_str());

		MonoDomain* rootDomain = mono_jit_init("AtlasJITRuntime");
		if (!rootDomain)
		{
			ATLAS_CORE_ERROR("Failed to initialize the Mono root domain.");
			return false;
		}

		s_Data->RootDomain = rootDomain;
		return true;
	}

	void ScriptEngine::UnloadAppDomain()
	{
		if (!s_Data || !s_Data->AppDomain)
		{
			return;
		}

		if (s_Data->RootDomain)
		{
			mono_domain_set(s_Data->RootDomain, false);
		}

		mono_domain_unload(s_Data->AppDomain);

		s_Data->AppDomain         = nullptr;
		s_Data->CoreAssembly      = nullptr;
		s_Data->CoreAssemblyImage = nullptr;
		s_Data->AppAssembly       = nullptr;
		s_Data->AppAssemblyImage  = nullptr;
	}

	void ScriptEngine::ShutdownMono()
	{
		if (!s_Data)
		{
			return;
		}

		UnloadAppDomain();

		if (s_Data->RootDomain)
		{
			mono_jit_cleanup(s_Data->RootDomain);
			s_Data->RootDomain = nullptr;
		}
	}

	bool ScriptEngine::LoadAssembly(const std::filesystem::path& filepath)
	{
		char domainName[] = "AtlasScriptRuntime";
		s_Data->AppDomain = mono_domain_create_appdomain(domainName, nullptr);
		if (!s_Data->AppDomain || !mono_domain_set(s_Data->AppDomain, true))
		{
			ATLAS_CORE_ERROR("Failed to create the Mono application domain.");
			return false;
		}

		s_Data->CoreAssembly = LoadMonoAssembly(filepath);
		if (!s_Data->CoreAssembly)
		{
			ATLAS_CORE_ERROR("Failed to load ScriptCore assembly: {}", filepath.string());
			return false;
		}

		s_Data->CoreAssemblyImage = mono_assembly_get_image(s_Data->CoreAssembly);
		return s_Data->CoreAssemblyImage != nullptr;
	}

	bool ScriptEngine::LoadAppAssembly(const std::filesystem::path& filepath)
	{
		s_Data->AppAssembly = LoadMonoAssembly(filepath);
		if (!s_Data->AppAssembly)
		{
			ATLAS_CORE_ERROR("Failed to load project script assembly: {}", filepath.string());
			return false;
		}

		s_Data->AppAssemblyImage = mono_assembly_get_image(s_Data->AppAssembly);
		return s_Data->AppAssemblyImage != nullptr;
	}

	bool ScriptEngine::ReloadAppAssembly()
	{
		if (!s_Data)
		{
			return false;
		}

		s_Data->EntityInstances   .clear();
		s_Data->EntityClasses     .clear();
		s_Data->EntityScriptFields.clear();
		s_Data->SceneContext = nullptr;
		s_Data->EntityClass  = ScriptClass();

		UnloadAppDomain();

		if (!LoadAssembly(s_Data->CoreAssemblyPath))
		{
			return false;
		}

		ScriptGlue::RegisterComponents();
		ScriptGlue::RegisterFunctions();

		s_Data->EntityClass = ScriptClass("Atlas", "Entity", true);

		if (!BuildScripts())
		{
			return false;
		}

		const std::filesystem::path assemblyPath = Project::GetScriptAssemblyPath();
		if (!LoadAppAssembly(assemblyPath))
		{
			return false;
		}

		LoadAssemblyClasses();

		return true;
	}

	MonoAssembly* ScriptEngine::LoadMonoAssembly(const std::filesystem::path& assemblyPath)
	{
		uint32_t fileSize = 0;
		char* fileData = Utils::ReadBytes(assemblyPath, &fileSize);
		if (!fileData)
		{
			ATLAS_CORE_ERROR("Could not read managed assembly '{}'.", assemblyPath.string());
			return nullptr;
		}

		MonoImageOpenStatus status;
		MonoImage* image = mono_image_open_from_data_full(fileData, fileSize, 1, &status, 0);
		if (status != MONO_IMAGE_OK)
		{
			ATLAS_CORE_ERROR("Could not open managed assembly '{}': {}", assemblyPath.string(), mono_image_strerror(status));
			delete[] fileData;
			return nullptr;
		}

		MonoAssembly* assembly = mono_assembly_load_from_full(image, assemblyPath.string().c_str(), &status, 0);
		mono_image_close(image);
		delete[] fileData;

		if (!assembly)
		{
			ATLAS_CORE_ERROR("Mono failed to load managed assembly '{}': {}", assemblyPath.string(), mono_image_strerror(status));
		}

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
			ATLAS_CORE_ERROR("Cannot discover project script classes because a managed assembly is not loaded.");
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

	MonoObject* ScriptEngine::GetManagedInstance(const UUID& entityID)
	{
		std::shared_ptr<ScriptInstance> scriptInstance = GetEntityScriptInstance(entityID);

		if (scriptInstance)
		{
			return scriptInstance->GetManagedObject();
		}

		return nullptr;
	}

	bool ScriptEngine::BuildScripts()
	{
		if (!Project::GetActive())
		{
			ATLAS_CORE_ERROR("Cannot build C# scripts because no project is active.");
			return false;
		}

		const std::filesystem::path executableDirectory = FileHelpers::GetExecutableDirectory();
		if (executableDirectory.empty())
		{
			ATLAS_CORE_ERROR("Unable to find the editor executable.");
			return false;
		}

		if (!std::filesystem::exists(s_Data->CoreAssemblyPath))
		{
			ATLAS_CORE_ERROR("Atlas-ScriptCore.dll was not found at '{}'.", s_Data->CoreAssemblyPath.string());
			return false;
		}

		return Utils::RunDotnetBuild(Project::GetScriptCSProjPath(), s_Data->CoreAssemblyPath);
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