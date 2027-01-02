#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scene/SceneSerializer.h"

#include "Atlas/src/Scene/Entity.h"
#include "Atlas/src/Scene/Components.h"
#include "Atlas/src/Renderer/SubTexture2D.h"
#include "Atlas/src/Project/Project.h"
#include "Atlas/src/Scripting/ScriptEngine.h"

#include <yaml-cpp/yaml.h>

namespace YAML
{
	template<>
	struct convert<Atlas::UUID>
	{
		static Node encode(const Atlas::UUID& rhs)
		{
			return Node((uint64_t)rhs);
		}

		static bool decode(const Node& node, Atlas::UUID& rhs)
		{
			if (!node.IsScalar())
				return false;

			rhs = Atlas::UUID(node.as<uint64_t>());
			return true;
		}
	};

	template<>
	struct convert<glm::vec2>
	{
		static Node encode(const glm::vec2& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.SetStyle(EmitterStyle::Flow);
			return node;
		}

		static bool decode(const Node& node, glm::vec2& rhs)
		{
			if (!node.IsSequence() || node.size() != 2)
				return false;

			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			return true;
		}
	};

	template<>
	struct convert<glm::vec3>
	{
		static Node encode(const glm::vec3& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.push_back(rhs.z);
			node.SetStyle(EmitterStyle::Flow);
			return node;
		}

		static bool decode(const Node& node, glm::vec3& rhs)
		{
			if (!node.IsSequence() || node.size() != 3)
				return false;

			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			rhs.z = node[2].as<float>();
			return true;
		}
	};

	template<>
	struct convert<glm::vec4>
	{
		static Node encode(const glm::vec4& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.push_back(rhs.z);
			node.push_back(rhs.w);
			node.SetStyle(EmitterStyle::Flow);
			return node;
		}

		static bool decode(const Node& node, glm::vec4& rhs)
		{
			if (!node.IsSequence() || node.size() != 4)
				return false;

			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			rhs.z = node[2].as<float>();
			rhs.w = node[3].as<float>();
			return true;
		}
	};

	template<>
	struct convert<std::unordered_set<Atlas::UUID>>
	{
		static Node encode(const std::unordered_set<Atlas::UUID>& rhs)
		{
			Node node;
			for (const Atlas::UUID& uuid : rhs)
			{
				node.push_back(uuid);
			}
			node.SetStyle(EmitterStyle::Flow);
			return node;
		}

		static bool decode(const Node& node, std::unordered_set<Atlas::UUID>& rhs)
		{
			if (!node.IsSequence())
				return false;

			for (const auto& element : node)
			{
				rhs.insert(element.as<Atlas::UUID>());
			}

			return true;
		}
	};
}
namespace Atlas
{
	YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec2& v)
	{
		out << YAML::Flow;
		out << YAML::BeginSeq << v.x << v.y << YAML::EndSeq;
		return out;
	}

	YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec3& v)
	{
		out << YAML::Flow;
		out << YAML::BeginSeq << v.x << v.y << v.z << YAML::EndSeq;
		return out;
	}

	YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec4& v)
	{
		out << YAML::Flow;
		out << YAML::BeginSeq << v.x << v.y << v.z << v.w << YAML::EndSeq;
		return out;
	}

	YAML::Emitter& operator<<(YAML::Emitter& out, const std::unordered_set<Atlas::UUID>& v)
	{
		out << YAML::Flow;
		out << YAML::BeginSeq;

		for (const Atlas::UUID& uuid : v)
		{
			out << uuid;
		}

		out << YAML::EndSeq;
		return out;
	}

	SceneSerializer::SceneSerializer(const std::shared_ptr<Scene>& scene)
		: m_Scene(scene)
	{}

	static void SerializeEntity(YAML::Emitter& out, Entity entity)
	{
		ATLAS_CORE_ASSERT(entity.HasComponent<IDComponent>());

		out << YAML::BeginMap; // Entity
		out << YAML::Key << "Entity" << YAML::Value << entity.GetUUID();

		if (entity.HasComponent<TagComponent>())
		{
			out << YAML::Key << "TagComponent";
			out << YAML::BeginMap; // TagComponent

			auto& tag = entity.GetComponent<TagComponent>().Tag;
			out << YAML::Key << "Tag" << YAML::Value << tag;

			out << YAML::EndMap; // TagComponent
		}

		if (entity.HasComponent<ActiveComponent>())
		{
			out << YAML::Key << "ActiveComponent";
			out << YAML::BeginMap; // ActiveComponent

			auto& activeComponent = entity.GetComponent<ActiveComponent>();
			out << YAML::Key << "Active"            << YAML::Value << activeComponent.Active;
			out << YAML::Key << "ActiveInHierarchy" << YAML::Value << activeComponent.ActiveInHierarchy;

			out << YAML::EndMap; // ActiveComponent
		}

		if (entity.HasComponent<HierarchyComponent>())
		{
			out << YAML::Key << "HierarchyComponent";
			out << YAML::BeginMap; // HierarchyComponent

			auto& hierarchyComponent = entity.GetComponent<HierarchyComponent>();
			out << YAML::Key << "ParentID"            << YAML::Value << hierarchyComponent.ParentID;
			out << YAML::Key << "DirectChildrenUUIDs" << YAML::Value << hierarchyComponent.DirectChildrenUUIDs;

			out << YAML::EndMap; // HierarchyComponent
		}

		if (entity.HasComponent<TransformComponent>())
		{
			out << YAML::Key << "TransformComponent";
			out << YAML::BeginMap; // TransformComponent

			auto& tc = entity.GetComponent<TransformComponent>();
			out << YAML::Key << "Translation" << YAML::Value << tc.Translation;
			out << YAML::Key << "Rotation"    << YAML::Value << tc.Rotation;
			out << YAML::Key << "Scale"       << YAML::Value << tc.Scale;

			out << YAML::EndMap; // TransformComponent
		}

		if (entity.HasComponent<CameraComponent>())
		{
			out << YAML::Key << "CameraComponent";
			out << YAML::BeginMap; // CameraComponent

			auto& cameraComponent = entity.GetComponent<CameraComponent>();
			auto& camera = cameraComponent.Camera;

			out << YAML::Key << "Camera" << YAML::Value;
			out << YAML::BeginMap; // Camera
			out << YAML::Key << "ProjectionType"   << YAML::Value << (int)camera.GetProjectionType();
			out << YAML::Key << "PerspectiveFOV"   << YAML::Value << camera.GetPerspectiveVerticalFOV();
			out << YAML::Key << "PerspectiveNear"  << YAML::Value << camera.GetPerspectiveNearClip();
			out << YAML::Key << "PerspectiveFar"   << YAML::Value << camera.GetPerspectiveFarClip();
			out << YAML::Key << "OrthographicSize" << YAML::Value << camera.GetOrthographicSize();
			out << YAML::Key << "OrthographicNear" << YAML::Value << camera.GetOrthographicNearClip();
			out << YAML::Key << "OrthographicFar"  << YAML::Value << camera.GetOrthographicFarClip();
			out << YAML::EndMap; // Camera

			out << YAML::Key << "FixedAspectRatio" << YAML::Value << cameraComponent.FixedAspectRatio;

			out << YAML::EndMap; // CameraComponent
		}

		if (entity.HasComponent<ScriptComponent>())
		{
			out << YAML::Key << "ScriptComponent";
			out << YAML::BeginMap; // ScriptComponent

			auto& scriptComponent = entity.GetComponent<ScriptComponent>();

			out << YAML::Key << "ClassName" << YAML::Value << scriptComponent.ClassName;

			auto& entityFields = ScriptEngine::GetScriptFieldMap(entity.GetUUID());
			if (!entityFields.empty())
			{
				out << YAML::Key << "ScriptFields" << YAML::Value;

				out << YAML::BeginSeq;
				for (auto& [fieldName, fieldInstance] : entityFields)
				{
					out << YAML::BeginMap; // ScriptFields

					out << YAML::Key << "Name" << YAML::Value << fieldName;
					out << YAML::Key << "Type" << YAML::Value << Utils::ScriptFieldTypeToString(fieldInstance.Field.Type);
					out << YAML::Key << "Data";
					switch (fieldInstance.Field.Type)
					{
					case ScriptFieldType::Float:   out << YAML::Value << fieldInstance.GetValue<float>    (); break;
					case ScriptFieldType::Double:  out << YAML::Value << fieldInstance.GetValue<double>   (); break;
					case ScriptFieldType::Bool:    out << YAML::Value << fieldInstance.GetValue<bool>     (); break;
					case ScriptFieldType::Char:    out << YAML::Value << fieldInstance.GetValue<int8_t>   (); break;
					case ScriptFieldType::Short:   out << YAML::Value << fieldInstance.GetValue<int16_t>  (); break;
					case ScriptFieldType::Int:     out << YAML::Value << fieldInstance.GetValue<int32_t>  (); break;
					case ScriptFieldType::Long:    out << YAML::Value << fieldInstance.GetValue<int64_t>  (); break;
					case ScriptFieldType::Byte:    out << YAML::Value << fieldInstance.GetValue<uint8_t>  (); break;
					case ScriptFieldType::UShort:  out << YAML::Value << fieldInstance.GetValue<uint16_t> (); break;
					case ScriptFieldType::UInt:    out << YAML::Value << fieldInstance.GetValue<uint32_t> (); break;
					case ScriptFieldType::ULong:   out << YAML::Value << fieldInstance.GetValue<uint64_t> (); break;
					case ScriptFieldType::Vector2: out << YAML::Value << fieldInstance.GetValue<glm::vec2>(); break;
					case ScriptFieldType::Vector3: out << YAML::Value << fieldInstance.GetValue<glm::vec3>(); break;
					case ScriptFieldType::Vector4: out << YAML::Value << fieldInstance.GetValue<glm::vec4>(); break;
					case ScriptFieldType::Entity:  out << YAML::Value << fieldInstance.GetValue<UUID>     (); break;
					default: ATLAS_CORE_ERROR("Field {0} ScriptFieldType {1} serialization not supported.", fieldName, (int)fieldInstance.Field.Type);
					}

					out << YAML::EndMap; // ScriptFields
				}
				out << YAML::EndSeq;
			}

			out << YAML::EndMap; // ScriptComponent
		}

		if (entity.HasComponent<SpriteRendererComponent>())
		{
			out << YAML::Key << "SpriteRendererComponent";
			out << YAML::BeginMap; // SpriteRendererComponent

			auto& spriteRendererComponent = entity.GetComponent<SpriteRendererComponent>();
			out << YAML::Key << "Type"  << YAML::Value << spriteRendererComponent.Type;
			out << YAML::Key << "Color" << YAML::Value << spriteRendererComponent.Color;

			if (spriteRendererComponent.Texture)
			{
				out << YAML::Key << "TexturePath" << YAML::Value << spriteRendererComponent.Texture->GetPath().string();
			}

			out << YAML::Key << "TilingFactor"         << YAML::Value << spriteRendererComponent.TilingFactor;
			out << YAML::Key << "SpriteSheet"          << YAML::Value << spriteRendererComponent.SpriteSheet;
			out << YAML::Key << "SubTextureCoords"     << YAML::Value << spriteRendererComponent.SubTextureCoords;
			out << YAML::Key << "SubTextureCellSize"   << YAML::Value << spriteRendererComponent.SubTextureCellSize;
			out << YAML::Key << "SubTextureSpriteSize" << YAML::Value << spriteRendererComponent.SubTextureSpriteSize;

			out << YAML::Key << "Thickness" << YAML::Value << spriteRendererComponent.Thickness;
			out << YAML::Key << "Fade"      << YAML::Value << spriteRendererComponent.Fade;

			out << YAML::Key << "Animated"            << YAML::Value << spriteRendererComponent.Animated;
			out << YAML::Key << "AnimationHorizontal" << YAML::Value << spriteRendererComponent.AnimationHorizontal;
			out << YAML::Key << "AnimationSpeedMs"    << YAML::Value << spriteRendererComponent.AnimationSpeedMs;
			out << YAML::Key << "AnimationFrames"     << YAML::Value << spriteRendererComponent.AnimationFrames;

			out << YAML::EndMap; // SpriteRendererComponent
		}

		out << YAML::EndMap; // Entity
	}

	void SceneSerializer::Serialize(const std::filesystem::path& path)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;

		out << YAML::Key << "Scene" << YAML::Value << m_Scene->m_Name;

		out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;
		for (auto entityID : m_Scene->m_Registry.view<entt::entity>())
		{
			Entity entity = { entityID, m_Scene.get() };
			if (!entity)
				return;

			SerializeEntity(out, entity);
		}
		out << YAML::EndSeq;

		if (m_Scene->GetPrimaryCamera() != nullptr)
		{
			out << YAML::Key << "Primary Camera" << YAML::Value << m_Scene->GetPrimaryCamera()->GetUUID();
		}

		out << YAML::EndMap;

		std::ofstream fout(path);
		fout << out.c_str();
	}

	void SceneSerializer::SerializeRuntime(const std::filesystem::path& path)
	{
		// Not implemented
		ATLAS_CORE_ASSERT(false);
	}

	bool SceneSerializer::Deserialize(const std::filesystem::path& path)
	{
		YAML::Node data;
		try
		{
			data = YAML::LoadFile(path.string());
		}
		catch (YAML::ParserException e)
		{
			ATLAS_CORE_ERROR("Failed to load .atlas file '{0}'\n     {1}", path.string(), e.what());
			return false;
		}

		if (!data["Scene"])
		{
			return false;
		}

		std::string sceneName = data["Scene"].as<std::string>();
		ATLAS_CORE_TRACE("Deserializing scene '{0}'", sceneName);
		m_Scene->m_Name = sceneName;

		auto entities = data["Entities"];
		if (entities)
		{
			for (auto entity : entities)
			{
				uint64_t uuid = entity["Entity"].as<Atlas::UUID>();

				std::string name;
				auto tagComponent = entity["TagComponent"];
				if (tagComponent)
					name = tagComponent["Tag"].as<std::string>();

				bool active            = true;
				bool activeInHierarchy = true;
				auto activeComponent = entity["ActiveComponent"];
				if (activeComponent)
				{
					if (activeComponent["Active"])
					{
						active            = activeComponent["Active"].as<bool>();
					}
					if (activeComponent["ActiveInHierarchy"])
					{
						activeInHierarchy = activeComponent["ActiveInHierarchy"].as<bool>();
					}
				}

				ATLAS_CORE_TRACE("Deserialized entity with ID = {0}, name = {1}", uuid, name);

				Entity* deserializedEntity = m_Scene->CreateEntity(uuid, name, UUID::Null, active, activeInHierarchy);

				//auto& deserializedEntityHierarchyComponent = newEntity->GetComponent<HierarchyComponent>();
				//deserializedEntityHierarchyComponent.ParentID = srcSceneRegistry.get<HierarchyComponent>(handle).ParentID;
				//deserializedEntityHierarchyComponent.DirectChildrenUUIDs = srcSceneRegistry.get<HierarchyComponent>(handle).DirectChildrenUUIDs;

				auto hierarchyComponent = entity["HierarchyComponent"];
				if (hierarchyComponent)
				{
					// Entities always have transforms
					auto& hc = deserializedEntity->GetComponent<HierarchyComponent>();

					if (hierarchyComponent["ParentID"])
					{
						hc.ParentID = hierarchyComponent["ParentID"].as<Atlas::UUID>();
					}

					if (hierarchyComponent["DirectChildrenUUIDs"])
					{
						hc.DirectChildrenUUIDs = hierarchyComponent["DirectChildrenUUIDs"].as<std::unordered_set<Atlas::UUID>>();
					}
				}

				auto transformComponent = entity["TransformComponent"];
				if (transformComponent)
				{
					// Entities always have transforms
					auto& tc = deserializedEntity->GetComponent<TransformComponent>();

					if (transformComponent["Translation"])
					{
						tc.Translation = transformComponent["Translation"].as<glm::vec3>();
					}

					if (transformComponent["Rotation"])
					{
						tc.Rotation = transformComponent["Rotation"].as<glm::vec3>();
					}

					if (transformComponent["Scale"])
					{
						tc.Scale = transformComponent["Scale"].as<glm::vec3>();
					}
				}

				auto cameraComponent = entity["CameraComponent"];
				if (cameraComponent)
				{
					auto& cc = deserializedEntity->AddComponent<CameraComponent>();

					auto cameraProps = cameraComponent["Camera"];
					if (cameraProps)
					{
						if (cameraProps["ProjectionType"])
						{
							cc.Camera.SetProjectionType((SceneCamera::ProjectionType)cameraProps["ProjectionType"].as<int>());
						}

						if (cameraProps["PerspectiveFOV"])
						{
							cc.Camera.SetPerspectiveVerticalFOV(cameraProps["PerspectiveFOV"].as<float>());
						}

						if (cameraProps["PerspectiveNear"])
						{
							cc.Camera.SetPerspectiveNearClip(cameraProps["PerspectiveNear"].as<float>());
						}

						if (cameraProps["PerspectiveFar"])
						{
							cc.Camera.SetPerspectiveFarClip(cameraProps["PerspectiveFar"].as<float>());
						}

						if (cameraProps["OrthographicSize"])
						{
							cc.Camera.SetOrthographicSize(cameraProps["OrthographicSize"].as<float>());
						}

						if (cameraProps["OrthographicNear"])
						{
							cc.Camera.SetOrthographicNearClip(cameraProps["OrthographicNear"].as<float>());
						}

						if (cameraProps["OrthographicFar"])
						{
							cc.Camera.SetOrthographicFarClip(cameraProps["OrthographicFar"].as<float>());
						}

						if (cameraComponent["FixedAspectRatio"])
						{
							cc.FixedAspectRatio = cameraComponent["FixedAspectRatio"].as<bool>();
						}
					}
				}

				auto scriptComponent = entity["ScriptComponent"];
				if (scriptComponent)
				{
					auto& sc = deserializedEntity->AddComponent<ScriptComponent>();

					if (scriptComponent["ClassName"])
					{
						sc.ClassName = scriptComponent["ClassName"].as<std::string>();
					}

					auto scriptFields = scriptComponent["ScriptFields"];

					if (scriptFields)
					{
						std::shared_ptr<ScriptClass> entityClass = ScriptEngine::GetEntityClass(sc.ClassName);
						// Will this always exist?
						ATLAS_CORE_ASSERT(entityClass);
						const auto& fields = entityClass->GetFields();
						auto& entityFields = ScriptEngine::GetScriptFieldMap(uuid);

						for (auto scriptField : scriptFields)
						{
							std::string fieldName;
							if (scriptField["Name"])
							{
								fieldName = scriptField["Name"].as<std::string>();
							}

							std::string typeString;
							if (scriptField["Type"])
							{
								typeString = scriptField["Type"].as<std::string>();
							}
							ScriptFieldType type = Utils::ScriptFieldTypeFromString(typeString);

							auto it = fields.find(fieldName);
							if (it == fields.end())
							{
								ATLAS_CORE_TRACE("Saved field {0} does not exist in the script anymore.", fieldName);
								continue;
							}

							ScriptFieldInstance& fieldInstance = entityFields[fieldName];
							fieldInstance.Field = it->second;

							if (scriptField["Data"])
							{
								switch (type)
								{
								case ScriptFieldType::Float:   fieldInstance.SetValue(scriptField["Data"].as<float>    ()); break;
								case ScriptFieldType::Double:  fieldInstance.SetValue(scriptField["Data"].as<double>   ()); break;
								case ScriptFieldType::Bool:    fieldInstance.SetValue(scriptField["Data"].as<bool>     ()); break;
								case ScriptFieldType::Char:    fieldInstance.SetValue(scriptField["Data"].as<int8_t>   ()); break;
								case ScriptFieldType::Short:   fieldInstance.SetValue(scriptField["Data"].as<int16_t>  ()); break;
								case ScriptFieldType::Int:     fieldInstance.SetValue(scriptField["Data"].as<int32_t>  ()); break;
								case ScriptFieldType::Long:    fieldInstance.SetValue(scriptField["Data"].as<int64_t>  ()); break;
								case ScriptFieldType::Byte:    fieldInstance.SetValue(scriptField["Data"].as<uint8_t>  ()); break;
								case ScriptFieldType::UShort:  fieldInstance.SetValue(scriptField["Data"].as<uint16_t> ()); break;
								case ScriptFieldType::UInt:    fieldInstance.SetValue(scriptField["Data"].as<uint32_t> ()); break;
								case ScriptFieldType::ULong:   fieldInstance.SetValue(scriptField["Data"].as<uint64_t> ()); break;
								case ScriptFieldType::Vector2: fieldInstance.SetValue(scriptField["Data"].as<glm::vec2>()); break;
								case ScriptFieldType::Vector3: fieldInstance.SetValue(scriptField["Data"].as<glm::vec3>()); break;
								case ScriptFieldType::Vector4: fieldInstance.SetValue(scriptField["Data"].as<glm::vec4>()); break;
								case ScriptFieldType::Entity:  fieldInstance.SetValue(scriptField["Data"].as<UUID>     ()); break;
								default: ATLAS_CORE_ERROR("Field {0} ScriptFieldType {1} deserialization not supported.", fieldName, (int)fieldInstance.Field.Type);
								}
							}
						}
					}
				}

				auto spriteRendererComponent = entity["SpriteRendererComponent"];
				if (spriteRendererComponent)
				{
					auto& src = deserializedEntity->AddComponent<SpriteRendererComponent>();
					src.Type = (SpriteRendererComponent::RenderType)spriteRendererComponent["Type"].as<int>();
					src.Color = spriteRendererComponent["Color"].as<glm::vec4>();
					if (spriteRendererComponent["TexturePath"])
					{
						std::string texturePath = spriteRendererComponent["TexturePath"].as<std::string>();
						auto path = Project::GetAssetPathFromLocalPath(texturePath);

						TextureSpecification specification{};
						specification.GenerateMips = false;
						specification.MinFilter    = ResizeFilter::Nearest;
						specification.MagFilter    = ResizeFilter::Nearest;

						src.Texture = Texture2D::Create(specification, 1, path.string());
						if (!src.Texture->IsLoaded())
						{
							src.ResetTextureValues();
						}
					}

					if (spriteRendererComponent["TilingFactor"])
					{
						src.TilingFactor = spriteRendererComponent["TilingFactor"].as<float>();
					}

					if (spriteRendererComponent["SpriteSheet"])
					{
						src.SpriteSheet = spriteRendererComponent["SpriteSheet"].as<bool>();
					}

					if (spriteRendererComponent["SubTextureCoords"])
					{
						src.SubTextureCoords = spriteRendererComponent["SubTextureCoords"].as<glm::vec2>();
					}

					if (spriteRendererComponent["SubTextureCellSize"])
					{
						src.SubTextureCellSize = spriteRendererComponent["SubTextureCellSize"].as<glm::vec2>();
					}

					if (spriteRendererComponent["SubTextureSpriteSize"])
					{
						src.SubTextureSpriteSize = spriteRendererComponent["SubTextureSpriteSize"].as<glm::vec2>();
					}

					if (spriteRendererComponent["Thickness"])
					{
						src.Thickness = spriteRendererComponent["Thickness"].as<float>();
					}

					if (spriteRendererComponent["Fade"])
					{
						src.Fade = spriteRendererComponent["Fade"].as<float>();
					}

					if (spriteRendererComponent["Animated"])
					{
						src.Animated = spriteRendererComponent["Animated"].as<bool>();
					}

					if (spriteRendererComponent["AnimationHorizontal"])
					{
						src.AnimationHorizontal = spriteRendererComponent["AnimationHorizontal"].as<bool>();
					}

					if (spriteRendererComponent["AnimationSpeedMs"])
					{
						src.AnimationSpeedMs = spriteRendererComponent["AnimationSpeedMs"].as<float>();
					}

					if (spriteRendererComponent["AnimationFrames"])
					{
						src.AnimationFrames = spriteRendererComponent["AnimationFrames"].as<int>();
					}

					if (src.SpriteSheet && src.Texture)
					{
						src.SubTexture = SubTexture2D::CreateFromCoords(src.Texture, src.SubTextureCoords, src.SubTextureCellSize, src.SubTextureSpriteSize);
					}
				}
			}
		}

		if (data["Primary Camera"])
		{
			uint64_t uuid = data["Primary Camera"].as<uint64_t>();
			Entity* primaryCamera = m_Scene->GetEntity(uuid);
			m_Scene->SetPrimaryCamera(primaryCamera);
			ATLAS_CORE_TRACE("Deserialized primary camera with ID = {0}, name = {1}", uuid, primaryCamera->GetName());
		}

		return true;
	}

	bool SceneSerializer::DeserializeRuntime(const std::filesystem::path& path)
	{
		// Not implemented
		ATLAS_CORE_ASSERT(false);
		return false;
	}
}