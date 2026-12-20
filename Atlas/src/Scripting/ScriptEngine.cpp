#include "Atlas/src/atlaspch.h"
#include "Atlas/src/Scripting/ScriptEngine.h"

#include "Atlas/src/Core/Input.h"
#include "Atlas/src/Core/KeyCodes.h"
#include "Atlas/src/Core/UUID.h"
#include "Atlas/src/Project/Project.h"
#include "Atlas/src/Scene/Components.h"
#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Scene/Scene.h"
#include "Atlas/src/Utils/PlatformUtils.h"

#ifdef ATLAS_PLATFORM_WINDOWS
	#include <Windows.h>
#endif

namespace Atlas
{
	namespace Utils
	{
		inline std::vector<std::string> CollectScriptNamesFromDirectory(const std::filesystem::path& scriptsDirectory)
		{
			std::vector<std::string> names;
			if (scriptsDirectory.empty() || !std::filesystem::exists(scriptsDirectory))
			{
				return names;
			}

			for (const auto& entry : std::filesystem::directory_iterator(scriptsDirectory))
			{
				if (!entry.is_regular_file() || entry.path().extension() != ".cpp")
				{
					continue;
				}

				std::string stem = entry.path().stem().string();
				if (!stem.empty() && stem[0] != '_')
				{
					names.push_back(stem);
				}
			}
			std::sort(names.begin(), names.end());
			return names;
		}

		inline bool ExecuteCommand(const std::string& command)
		{
			ATLAS_CORE_INFO("Running command: {0}", command);
			return std::system(command.c_str()) == 0;
		}

		inline std::string ExecuteCommandCapture(const std::string& command)
		{
			std::string output;
			std::array<char, 512> buffer{};
			FILE* pipe = _popen(command.c_str(), "r");
			if (!pipe)
			{
				return output;
			}

			while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr)
			{
				output += buffer.data();
			}

			_pclose(pipe);
			return output;
		}

		inline bool IsValidIdentifier(const std::string& name)
		{
			if (name.empty() || !(std::isalpha(static_cast<unsigned char>(name[0])) || name[0] == '_'))
			{
				return false;
			}

			for (size_t i = 1; i < name.size(); ++i)
			{
				unsigned char c = static_cast<unsigned char>(name[i]);
				if (!(std::isalnum(c) || c == '_'))
				{
					return false;
				}
			}

			return true;
		}

#ifdef _WIN32
		struct VisualStudioInfo
		{
			std::string InstallPath;
			std::string InstallVersion;
		};

		inline std::filesystem::path FindVsWhere()
		{
			const char* pf86 = std::getenv("ProgramFiles(x86)");
			if (!pf86)
			{
				return {};
			}

			std::filesystem::path vswhere = std::filesystem::path(pf86) /
				"Microsoft Visual Studio" / "Installer" / "vswhere.exe";
			return std::filesystem::exists(vswhere) ? vswhere : std::filesystem::path{};
		}

		inline VisualStudioInfo QueryLatestVisualStudioInfo()
		{
			auto vsWhere = FindVsWhere();
			if (vsWhere.empty())
			{
				return {};
			}

			auto query = [&](const char* prop) -> std::string
				{
					std::string cmd = "\"" + vsWhere.string() + "\" -latest -products * "
						"-requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 "
						"-property " + prop;
					return FileHelpers::TrimString(ExecuteCommandCapture(cmd));
				};

			return { query("installationPath"), query("installationVersion") };
		}

		inline std::string FindSupportedVisualStudioGenerator(const std::string& installVersion)
		{
			auto dot = installVersion.find('.');
			if (dot == std::string::npos)
			{
				return {};
			}

			std::string major     = installVersion.substr(0, dot);
			std::string cmakeHelp = ExecuteCommandCapture("cmake --help");
			std::string prefix    = "Visual Studio " + major + " ";
			auto pos = cmakeHelp.find(prefix);
			if (pos == std::string::npos)
			{
				return {};
			}

			auto end              = cmakeHelp.find_first_of("\r\n", pos);
			std::string generator = cmakeHelp.substr(pos, end - pos);
			auto eq               = generator.find("  =");
			if (eq != std::string::npos)
			{
				generator = generator.substr(0, eq);
			}
			return FileHelpers::TrimString(generator);
		}

		inline std::filesystem::path FindNinjaInVisualStudio(const std::filesystem::path& visualStudioRoot)
		{
			if (visualStudioRoot.empty())
			{
				return {};
			}

			std::filesystem::path bundled = visualStudioRoot /
				"Common7" / "IDE" / "CommonExtensions" / "Microsoft" / "CMake" / "Ninja" / "ninja.exe";
			return std::filesystem::exists(bundled) ? bundled : std::filesystem::path{};
		}
#endif

		struct ScannedField
		{
			std::string TypeToken;
			std::string Name;
			const char* EnumName = "AtlasFieldType::None";
		};

		static std::vector<ScannedField> ScanAtlasFields(const std::filesystem::path& cppPath)
		{
			std::vector<ScannedField> fields;
			std::ifstream in(cppPath);
			std::string line;

			while (std::getline(in, line))
			{
				auto marker = line.find("ATLAS_FIELD");
				if (marker == std::string::npos)
					continue;

				std::string rest = FileHelpers::TrimString(line.substr(marker + 11)); // after ATLAS_FIELD
				auto semi = rest.find(';');
				if (semi != std::string::npos)
					rest = rest.substr(0, semi);
				auto eq = rest.find('=');
				if (eq != std::string::npos)
					rest = rest.substr(0, eq);

				rest = FileHelpers::TrimString(rest);
				// Split last token (Name) from preceding tokens (Type)
				auto lastSpace = rest.find_last_of(" \t");
				if (lastSpace == std::string::npos)
					continue;

				ScannedField f;
				f.Name = FileHelpers::TrimString(rest.substr(lastSpace + 1));
				f.TypeToken = FileHelpers::TrimString(rest.substr(0, lastSpace));

				if (f.TypeToken == "bool")             f.EnumName = "AtlasFieldType::Bool";
				else if (f.TypeToken == "int32_t" || f.TypeToken == "int") f.EnumName = "AtlasFieldType::Int";
				else if (f.TypeToken == "float")            f.EnumName = "AtlasFieldType::Float";
				else if (f.TypeToken == "AtlasVec3")        f.EnumName = "AtlasFieldType::Vec3";
				else if (f.TypeToken == "AtlasEntityID")    f.EnumName = "AtlasFieldType::Entity";
				else if (f.TypeToken == "AtlasAssetHandle") f.EnumName = "AtlasFieldType::Texture";
				else continue;

				if (Utils::IsValidIdentifier(f.Name))
					fields.push_back(std::move(f));
			}
			return fields;
		}
	}

	static ScriptEngine s_Instance;

	std::filesystem::path s_ScriptsDirectory;
	std::filesystem::path s_BinaryDirectory;
	std::filesystem::path s_BuildDirectory;
	Scene* s_RuntimeScene = nullptr;

#ifdef ATLAS_PLATFORM_WINDOWS
	HMODULE s_ScriptDLL = nullptr;
#else
	void*   s_ScriptDLL = nullptr;
#endif
	ScriptEngine::CreateScriptFn  s_CreateScriptFn  = nullptr;
	ScriptEngine::DestroyScriptFn s_DestroyScriptFn = nullptr;
	ScriptEngine::ScriptFieldsFn  s_ScriptFieldsFn  = nullptr;

	ScriptEngine& ScriptEngine::Get()
	{
		return s_Instance;
	}

	AtlasVec3 ScriptEngine::GetEntityPosition(uint64_t entityID) const
	{
		if (!s_RuntimeScene)
		{
			return {};
		}

		if (Entity* entity = s_RuntimeScene->GetEntity(UUID(entityID)))
		{
			const auto& t = entity->GetComponent<TransformComponent>().Translation;
			return { t.x, t.y, t.z };
		}

		return {};
	}

	void ScriptEngine::SetEntityPosition(uint64_t entityID, AtlasVec3 position)
	{
		if (!s_RuntimeScene)
		{
			return;
		}

		if (Entity* entity = s_RuntimeScene->GetEntity(UUID(entityID)))
		{
			entity->GetComponent<TransformComponent>().Translation = { position.x, position.y, position.z };
		}
	}

	bool ScriptEngine::IsKeyPressed(AtlasKeyCode keyCode) const
	{
		switch (keyCode)
		{
			case AtlasKeyCode::Space:        return Input::IsKeyPressed(Key::Space);
			case AtlasKeyCode::Apostrophe:   return Input::IsKeyPressed(Key::Apostrophe);
			case AtlasKeyCode::Comma:        return Input::IsKeyPressed(Key::Comma);
			case AtlasKeyCode::Minus:        return Input::IsKeyPressed(Key::Minus);
			case AtlasKeyCode::Period:       return Input::IsKeyPressed(Key::Period);
			case AtlasKeyCode::Slash:        return Input::IsKeyPressed(Key::Slash);

			case AtlasKeyCode::D0:           return Input::IsKeyPressed(Key::D0);
			case AtlasKeyCode::D1:           return Input::IsKeyPressed(Key::D1);
			case AtlasKeyCode::D2:           return Input::IsKeyPressed(Key::D2);
			case AtlasKeyCode::D3:           return Input::IsKeyPressed(Key::D3);
			case AtlasKeyCode::D4:           return Input::IsKeyPressed(Key::D4);
			case AtlasKeyCode::D5:           return Input::IsKeyPressed(Key::D5);
			case AtlasKeyCode::D6:           return Input::IsKeyPressed(Key::D6);
			case AtlasKeyCode::D7:           return Input::IsKeyPressed(Key::D7);
			case AtlasKeyCode::D8:           return Input::IsKeyPressed(Key::D8);
			case AtlasKeyCode::D9:           return Input::IsKeyPressed(Key::D9);

			case AtlasKeyCode::Semicolon:    return Input::IsKeyPressed(Key::Semicolon);
			case AtlasKeyCode::Equal:        return Input::IsKeyPressed(Key::Equal);

			case AtlasKeyCode::A:            return Input::IsKeyPressed(Key::A);
			case AtlasKeyCode::B:            return Input::IsKeyPressed(Key::B);
			case AtlasKeyCode::C:            return Input::IsKeyPressed(Key::C);
			case AtlasKeyCode::D:            return Input::IsKeyPressed(Key::D);
			case AtlasKeyCode::E:            return Input::IsKeyPressed(Key::E);
			case AtlasKeyCode::F:            return Input::IsKeyPressed(Key::F);
			case AtlasKeyCode::G:            return Input::IsKeyPressed(Key::G);
			case AtlasKeyCode::H:            return Input::IsKeyPressed(Key::H);
			case AtlasKeyCode::I:            return Input::IsKeyPressed(Key::I);
			case AtlasKeyCode::J:            return Input::IsKeyPressed(Key::J);
			case AtlasKeyCode::K:            return Input::IsKeyPressed(Key::K);
			case AtlasKeyCode::L:            return Input::IsKeyPressed(Key::L);
			case AtlasKeyCode::M:            return Input::IsKeyPressed(Key::M);
			case AtlasKeyCode::N:            return Input::IsKeyPressed(Key::N);
			case AtlasKeyCode::O:            return Input::IsKeyPressed(Key::O);
			case AtlasKeyCode::P:            return Input::IsKeyPressed(Key::P);
			case AtlasKeyCode::Q:            return Input::IsKeyPressed(Key::Q);
			case AtlasKeyCode::R:            return Input::IsKeyPressed(Key::R);
			case AtlasKeyCode::S:            return Input::IsKeyPressed(Key::S);
			case AtlasKeyCode::T:            return Input::IsKeyPressed(Key::T);
			case AtlasKeyCode::U:            return Input::IsKeyPressed(Key::U);
			case AtlasKeyCode::V:            return Input::IsKeyPressed(Key::V);
			case AtlasKeyCode::W:            return Input::IsKeyPressed(Key::W);
			case AtlasKeyCode::X:            return Input::IsKeyPressed(Key::X);
			case AtlasKeyCode::Y:            return Input::IsKeyPressed(Key::Y);
			case AtlasKeyCode::Z:            return Input::IsKeyPressed(Key::Z);

			case AtlasKeyCode::LeftBracket:  return Input::IsKeyPressed(Key::LeftBracket);
			case AtlasKeyCode::Backslash:    return Input::IsKeyPressed(Key::Backslash);
			case AtlasKeyCode::RightBracket: return Input::IsKeyPressed(Key::RightBracket);
			case AtlasKeyCode::GraveAccent:  return Input::IsKeyPressed(Key::GraveAccent);

			case AtlasKeyCode::World1:       return Input::IsKeyPressed(Key::World1);
			case AtlasKeyCode::World2:       return Input::IsKeyPressed(Key::World2);

			case AtlasKeyCode::Escape:       return Input::IsKeyPressed(Key::Escape);
			case AtlasKeyCode::Enter:        return Input::IsKeyPressed(Key::Enter);
			case AtlasKeyCode::Tab:          return Input::IsKeyPressed(Key::Tab);
			case AtlasKeyCode::Backspace:    return Input::IsKeyPressed(Key::Backspace);
			case AtlasKeyCode::Insert:       return Input::IsKeyPressed(Key::Insert);
			case AtlasKeyCode::Delete:       return Input::IsKeyPressed(Key::Delete);
			case AtlasKeyCode::Right:        return Input::IsKeyPressed(Key::Right);
			case AtlasKeyCode::Left:         return Input::IsKeyPressed(Key::Left);
			case AtlasKeyCode::Down:         return Input::IsKeyPressed(Key::Down);
			case AtlasKeyCode::Up:           return Input::IsKeyPressed(Key::Up);
			case AtlasKeyCode::PageUp:       return Input::IsKeyPressed(Key::PageUp);
			case AtlasKeyCode::PageDown:     return Input::IsKeyPressed(Key::PageDown);
			case AtlasKeyCode::Home:         return Input::IsKeyPressed(Key::Home);
			case AtlasKeyCode::End:          return Input::IsKeyPressed(Key::End);
			case AtlasKeyCode::CapsLock:     return Input::IsKeyPressed(Key::CapsLock);
			case AtlasKeyCode::ScrollLock:   return Input::IsKeyPressed(Key::ScrollLock);
			case AtlasKeyCode::NumLock:      return Input::IsKeyPressed(Key::NumLock);
			case AtlasKeyCode::PrintScreen:  return Input::IsKeyPressed(Key::PrintScreen);
			case AtlasKeyCode::Pause:        return Input::IsKeyPressed(Key::Pause);
			case AtlasKeyCode::F1:           return Input::IsKeyPressed(Key::F1);
			case AtlasKeyCode::F2:           return Input::IsKeyPressed(Key::F2);
			case AtlasKeyCode::F3:           return Input::IsKeyPressed(Key::F3);
			case AtlasKeyCode::F4:           return Input::IsKeyPressed(Key::F4);
			case AtlasKeyCode::F5:           return Input::IsKeyPressed(Key::F5);
			case AtlasKeyCode::F6:           return Input::IsKeyPressed(Key::F6);
			case AtlasKeyCode::F7:           return Input::IsKeyPressed(Key::F7);
			case AtlasKeyCode::F8:           return Input::IsKeyPressed(Key::F8);
			case AtlasKeyCode::F9:           return Input::IsKeyPressed(Key::F9);
			case AtlasKeyCode::F10:          return Input::IsKeyPressed(Key::F10);
			case AtlasKeyCode::F11:          return Input::IsKeyPressed(Key::F11);
			case AtlasKeyCode::F12:          return Input::IsKeyPressed(Key::F12);
			case AtlasKeyCode::F13:          return Input::IsKeyPressed(Key::F13);
			case AtlasKeyCode::F14:          return Input::IsKeyPressed(Key::F14);
			case AtlasKeyCode::F15:          return Input::IsKeyPressed(Key::F15);
			case AtlasKeyCode::F16:          return Input::IsKeyPressed(Key::F16);
			case AtlasKeyCode::F17:          return Input::IsKeyPressed(Key::F17);
			case AtlasKeyCode::F18:          return Input::IsKeyPressed(Key::F18);
			case AtlasKeyCode::F19:          return Input::IsKeyPressed(Key::F19);
			case AtlasKeyCode::F20:          return Input::IsKeyPressed(Key::F20);
			case AtlasKeyCode::F21:          return Input::IsKeyPressed(Key::F21);
			case AtlasKeyCode::F22:          return Input::IsKeyPressed(Key::F22);
			case AtlasKeyCode::F23:          return Input::IsKeyPressed(Key::F23);
			case AtlasKeyCode::F24:          return Input::IsKeyPressed(Key::F24);
			case AtlasKeyCode::F25:          return Input::IsKeyPressed(Key::F25);

			case AtlasKeyCode::KP0:          return Input::IsKeyPressed(Key::KP0);
			case AtlasKeyCode::KP1:          return Input::IsKeyPressed(Key::KP1);
			case AtlasKeyCode::KP2:          return Input::IsKeyPressed(Key::KP2);
			case AtlasKeyCode::KP3:          return Input::IsKeyPressed(Key::KP3);
			case AtlasKeyCode::KP4:          return Input::IsKeyPressed(Key::KP4);
			case AtlasKeyCode::KP5:          return Input::IsKeyPressed(Key::KP5);
			case AtlasKeyCode::KP6:          return Input::IsKeyPressed(Key::KP6);
			case AtlasKeyCode::KP7:          return Input::IsKeyPressed(Key::KP7);
			case AtlasKeyCode::KP8:          return Input::IsKeyPressed(Key::KP8);
			case AtlasKeyCode::KP9:          return Input::IsKeyPressed(Key::KP9);
			case AtlasKeyCode::KPDecimal:    return Input::IsKeyPressed(Key::KPDecimal);
			case AtlasKeyCode::KPDivide:     return Input::IsKeyPressed(Key::KPDivide);
			case AtlasKeyCode::KPMultiply:   return Input::IsKeyPressed(Key::KPMultiply);
			case AtlasKeyCode::KPSubtract:   return Input::IsKeyPressed(Key::KPSubtract);
			case AtlasKeyCode::KPAdd:        return Input::IsKeyPressed(Key::KPAdd);
			case AtlasKeyCode::KPEnter:      return Input::IsKeyPressed(Key::KPEnter);
			case AtlasKeyCode::KPEqual:      return Input::IsKeyPressed(Key::KPEqual);

			case AtlasKeyCode::LeftShift:    return Input::IsKeyPressed(Key::LeftShift);
			case AtlasKeyCode::LeftControl:  return Input::IsKeyPressed(Key::LeftControl);
			case AtlasKeyCode::LeftAlt:      return Input::IsKeyPressed(Key::LeftAlt);
			case AtlasKeyCode::LeftSuper:    return Input::IsKeyPressed(Key::LeftSuper);
			case AtlasKeyCode::RightShift:   return Input::IsKeyPressed(Key::RightShift);
			case AtlasKeyCode::RightControl: return Input::IsKeyPressed(Key::RightControl);
			case AtlasKeyCode::RightAlt:     return Input::IsKeyPressed(Key::RightAlt);
			case AtlasKeyCode::RightSuper:   return Input::IsKeyPressed(Key::RightSuper);
			case AtlasKeyCode::Menu:         return Input::IsKeyPressed(Key::Menu);

			default:           return false;
		}
	}

	void ScriptEngine::LogInfo(const char* message) const
	{
		if (message)
		{
			ATLAS_INFO("[Script] {0}", message);
		}
	}

	void ScriptEngine::Init(const std::filesystem::path& scriptsDirectory)
	{
		std::filesystem::path templateDirectory(ATLAS_SCRIPT_TEMPLATE_DIR);

		s_ScriptsDirectory = scriptsDirectory;
		s_BuildDirectory   = scriptsDirectory / "build";
		s_BinaryDirectory  = scriptsDirectory / "bin";

		FileHelpers::CreateDirectoryIfNeeded(s_BuildDirectory);
		FileHelpers::CreateDirectoryIfNeeded(s_BinaryDirectory);

		FileHelpers::CopyFileIfMissing("AtlasScriptAPI.h",     templateDirectory, s_BuildDirectory);
		FileHelpers::CopyFileIfMissing("CMakeLists.txt",       templateDirectory, s_BuildDirectory);

		RegenerateScriptRegistry();
	}

	void ScriptEngine::RegenerateScriptRegistry()
	{
		auto scriptNames = Utils::CollectScriptNamesFromDirectory(s_ScriptsDirectory);

		std::ostringstream ss;
		ss << "// Auto-generated by AtlasEditor\n";
		ss << "#include \"AtlasScriptAPI.h\"\n";
		ss << "#include <cstddef>\n";
		ss << "#include <cstring>\n";
		ss << "#include <string_view>\n\n";

		for (const auto& name : scriptNames)
		{
			std::filesystem::path scriptPath = std::filesystem::relative(s_ScriptsDirectory / (name + ".cpp"), s_BuildDirectory);
			ss << "#include \"" << scriptPath.generic_string() << "\"\n";
		}
		ss << "\n";

		ss << "#ifdef _WIN32\n#define SCRIPT_EXPORT extern \"C\" __declspec(dllexport)\n#define SCRIPT_CALL __cdecl\n#else\n#define SCRIPT_EXPORT extern \"C\" __attribute__((visibility(\"default\")))\n#define SCRIPT_CALL\n#endif\n\n";

		ss << "template <typename TScript, typename TMember>\n"
			<< "static AtlasScriptValue Atlas_ReadDefault(const TScript& d, TMember TScript::* m, AtlasFieldType t)\n"
			<< "{\n\tAtlasScriptValue v{}; v.Type = t;\n"
			<< "\tstd::memcpy(&v.Bool, &(d.*m), sizeof(TMember));\n\treturn v;\n}\n\n";

		ss << "SCRIPT_EXPORT Script* SCRIPT_CALL CreateScriptFn(const char* name)\n{\n";
		ss << "\tif (!name) return nullptr;\n";
		ss << "\tstd::string_view sv(name);\n";
		for (const auto& name : scriptNames)
			ss << "\tif (sv == \"" << name << "\") return new " << name << "();\n";
		ss << "\treturn nullptr;\n}\n\n";

		ss << "SCRIPT_EXPORT void SCRIPT_CALL DestroyScriptFn(Script* script)\n{\n\tdelete script;\n}\n\n";

		for (const auto& name : scriptNames)
		{
			auto fields = Utils::ScanAtlasFields(s_ScriptsDirectory / (name + ".cpp"));
			ss << "static const AtlasScriptFieldDesc* Get" << name << "Fields(size_t* outCount)\n{\n";
			if (fields.empty())
			{
				ss << "\t*outCount = 0;\n\treturn nullptr;\n}\n\n";
				continue;
			}
			ss << "\tstatic const " << name << " s_Defaults{};\n";
			ss << "\tstatic const AtlasScriptFieldDesc s_Fields[] = {\n";
			for (const auto& f : fields)
			{
				ss << "\t\t{ \"" << f.Name << "\", " << f.EnumName << ", offsetof(" << name << ", " << f.Name << "), "
					<< "Atlas_ReadDefault(s_Defaults, &" << name << "::" << f.Name << ", " << f.EnumName << ") },\n";
			}
			ss << "\t};\n\t*outCount = sizeof(s_Fields) / sizeof(s_Fields[0]);\n\treturn s_Fields;\n}\n\n";
		}

		ss << "SCRIPT_EXPORT const AtlasScriptFieldDesc* SCRIPT_CALL ScriptFieldsFn(const char* name, size_t* outCount)\n{\n";
		ss << "\tif (!outCount) return nullptr;\n\t*outCount = 0;\n\tif (!name) return nullptr;\n\tstd::string_view sv(name);\n";
		for (const auto& name : scriptNames)
			ss << "\tif (sv == \"" << name << "\") return Get" << name << "Fields(outCount);\n";
		ss << "\treturn nullptr;\n}\n";

		std::ofstream out(s_BuildDirectory / "_ScriptRegistry.cpp", std::ios::trunc);
		out << ss.str();
	}

	bool ScriptEngine::Build()
	{
		if (!std::filesystem::exists(s_BuildDirectory / "CMakeLists.txt"))
		{
			ATLAS_CORE_ERROR("Failed to find CMakeLists at '{0}'", s_BuildDirectory.string());
			return false;
		}
		std::filesystem::path compiledBuildDirectory = s_BuildDirectory / ".atlas_build";

#ifdef _WIN32
		Utils::VisualStudioInfo visualStudio = Utils::QueryLatestVisualStudioInfo();

		std::vector<std::string> visualStudioGenerators;
		std::string detected = Utils::FindSupportedVisualStudioGenerator(visualStudio.InstallVersion);
		if (!detected.empty())
		{
			visualStudioGenerators.push_back(detected);
		}

		for (const char* fallback : { "Visual Studio 17 2022", "Visual Studio 16 2019" })
		{
			if (std::find(visualStudioGenerators.begin(), visualStudioGenerators.end(), fallback) == visualStudioGenerators.end())
			{
				visualStudioGenerators.push_back(fallback);
			}
		}

		for (const auto& gen : visualStudioGenerators)
		{
			std::string configCommand = "cmake -S \"" + s_BuildDirectory.string() + "\" -B \"" + compiledBuildDirectory.string() +
				"\" -G \"" + gen + "\" -A x64";

			FileHelpers::CleanDirectory(compiledBuildDirectory);

			if (Utils::ExecuteCommand(configCommand))
			{
				std::string buildCommand = "cmake --build \"" + compiledBuildDirectory.string() + "\" --config Release";
				if (Utils::ExecuteCommand(buildCommand))
				{
					return true;
				}
			}
		}

		if (!visualStudio.InstallPath.empty())
		{
			std::filesystem::path vcvars = std::filesystem::path(visualStudio.InstallPath) /
				"VC" / "Auxiliary" / "Build" / "vcvars64.bat";

			if (std::filesystem::exists(vcvars))
			{
				std::filesystem::path ninja = Utils::FindNinjaInVisualStudio(visualStudio.InstallPath);
				std::string generatorArgs = ninja.empty()
					? "-G \"NMake Makefiles\" -DCMAKE_BUILD_TYPE=Release"
					: "-G \"Ninja\" -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM=\"" + ninja.string() + "\"";

				std::string command =
					"cmd /c \"call \"" + vcvars.string() + "\" >nul 2>&1 && "
					"cmake -S \"" + s_BuildDirectory.string() + "\" -B \"" + compiledBuildDirectory.string() + "\" " + generatorArgs + " && "
					"cmake --build \"" + compiledBuildDirectory.string() + "\" --config Release\"";

				FileHelpers::CleanDirectory(compiledBuildDirectory);
				if (Utils::ExecuteCommand(command))
				{
					return true;
				}
			}
		}

		ATLAS_CORE_ERROR("Failed to configure/build scripts at '{0}'", compiledBuildDirectory.string());
		return false;
#else
		std::string configCommand = "cmake -S \"" + s_BuildDirectory.string() + "\" -B \"" + compiledBuildDirectory.string() + "\" -DCMAKE_BUILD_TYPE=Release";
		std::string buildCommand = "cmake --build \"" + compiledBuildDirectory.string() + "\" --config Release";
		
		FileHelpers::CleanDirectory(compiledBuildDirectory);
		return Utils::ExecuteCommand(configCommand) && Utils::ExecuteCommand(buildCommand);
#endif
	}

	void ScriptEngine::Unload()
	{
#ifdef ATLAS_PLATFORM_WINDOWS
		if (s_ScriptDLL)
		{
			FreeLibrary(s_ScriptDLL);
			s_ScriptDLL = nullptr;
		}
#endif
		s_CreateScriptFn  = nullptr;
		s_DestroyScriptFn = nullptr;
		s_ScriptFieldsFn  = nullptr;
	}

	bool ScriptEngine::Load()
	{
		Unload();

#ifdef ATLAS_PLATFORM_WINDOWS
		std::filesystem::path dllPath = s_BinaryDirectory / "ProjectScripts.dll";
		if (!std::filesystem::exists(dllPath))
		{
			ATLAS_CORE_ERROR("Failed find dll at '{0}'", dllPath.string());
			return false;
		}

		s_ScriptDLL = LoadLibraryA(dllPath.string().c_str());
		if (!s_ScriptDLL)
		{
			ATLAS_CORE_ERROR("Failed to load dll at '{0}'", dllPath.string());
			return false;
		}

		s_CreateScriptFn  = reinterpret_cast<CreateScriptFn> (GetProcAddress(s_ScriptDLL, "CreateScriptFn"));
		s_DestroyScriptFn = reinterpret_cast<DestroyScriptFn>(GetProcAddress(s_ScriptDLL, "DestroyScriptFn"));
		s_ScriptFieldsFn  = reinterpret_cast<ScriptFieldsFn> (GetProcAddress(s_ScriptDLL, "ScriptFieldsFn"));
		if (!s_CreateScriptFn || !s_DestroyScriptFn)
		{
			ATLAS_CORE_ERROR("Failed to load script exports (GetLastError={0})", GetLastError());
			Unload();
			return false;
		}

		return true;
#else
		return false;
#endif
	}

	bool ScriptEngine::CreateScriptFile(const std::string& scriptName)
	{
		if (s_ScriptsDirectory.empty() || !Utils::IsValidIdentifier(scriptName))
		{
			ATLAS_CORE_ERROR("Script {0} not found at '{1}'", scriptName, s_ScriptsDirectory.string());
			return false;
		}

		std::filesystem::path scriptPath = s_ScriptsDirectory / (scriptName + ".cpp");
		if (std::filesystem::exists(scriptPath))
		{
			ATLAS_CORE_ERROR("Script {0} already exists at '{1}'", scriptName, s_ScriptsDirectory.string());
			return false;
		}

		std::ofstream out(scriptPath);
		out << "#include \"AtlasScriptAPI.h\"\n\n";
		out << "class " << scriptName << " : public Script\n{\n";
		out << "public:\n";
		out << "\tvoid OnCreate() override {}\n\n";
		out << "\tvoid OnUpdate(float dt) override\n\t{\n\t\t(void)dt;\n\t}\n\n";
		out << "\tvoid OnDestroy() override {}\n";
		out << "};\n";
		out.close();

		RegenerateScriptRegistry();
		return true;
	}

	void ScriptEngine::SetRuntimeScene(Scene* scene)
	{
		s_RuntimeScene = scene;
	}

	ScriptEngine::CreateScriptFn ScriptEngine::GetCreateScriptFn()
	{
		return s_CreateScriptFn;
	}

	ScriptEngine::DestroyScriptFn ScriptEngine::GetDestroyScriptFn()
	{
		return s_DestroyScriptFn;
	}

	ScriptEngine::ScriptFieldsFn ScriptEngine::GetScriptFieldsFn()
	{
		return s_ScriptFieldsFn;
	}

	std::vector<std::string> ScriptEngine::GetAvailableScriptNames(const std::filesystem::path& scriptsDirectory)
	{
		if (scriptsDirectory.empty())
		{
			return {};
		}

		return Utils::CollectScriptNamesFromDirectory(scriptsDirectory);
	}
}