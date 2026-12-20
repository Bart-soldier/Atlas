#pragma once

#include "Atlas/src/Core/UUID.h"

#include "Atlas/src/Core/Timestep.h"
#include "Atlas/src/Renderer/SubTexture2D.h"
#include "Atlas/src/Scene/SceneCamera.h"

#include "Atlas/assets/scripting/templates/AtlasScriptAPI.h"

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

namespace Atlas
{
	struct IDComponent
	{
		UUID ID;

		IDComponent() = default;
		IDComponent(const IDComponent&) = default;
		IDComponent(const UUID& id) : ID(id) {}
	};

	struct TagComponent
	{
		std::string Tag;

		TagComponent() = default;
		TagComponent(const TagComponent&) = default;
		TagComponent(const std::string& tag)
			: Tag(tag) {}
	};

	struct ActiveComponent
	{
		bool Active            = true;
		bool ActiveInHierarchy = true;

		ActiveComponent() = default;
		ActiveComponent(const ActiveComponent&) = default;
		ActiveComponent(const bool& active, const bool& activeInHierarchy)
			: Active(active), ActiveInHierarchy(activeInHierarchy) {}
	};

	struct HierarchyComponent
	{
		UUID ParentID{ UUID::Null };
		std::unordered_set<UUID> DirectChildrenUUIDs;

		HierarchyComponent() = default;
		HierarchyComponent(const HierarchyComponent&) = default;
		HierarchyComponent(const UUID& parentID, const std::unordered_set<UUID>& directChildrenUUIDs)
			: ParentID(parentID), DirectChildrenUUIDs(directChildrenUUIDs) {}
	};

	struct TransformComponent
	{
		glm::vec3 Translation = { 0.0f, 0.0f, 0.0f };
		glm::vec3 Rotation    = { 0.0f, 0.0f, 0.0f };
		glm::vec3 Scale       = { 1.0f, 1.0f, 1.0f };

		TransformComponent() = default;
		TransformComponent(const TransformComponent&) = default;
		TransformComponent(const glm::vec3& translation)
			: Translation(translation) {}

		glm::mat4 GetTransform() const
		{
			glm::mat4 rotation = glm::toMat4(glm::quat(Rotation));

			return glm::translate(glm::mat4(1.0f), Translation)
				* rotation
				* glm::scale(glm::mat4(1.0f), Scale);
		}

		glm::vec4 GetDirection() const
		{
			return glm::toMat4(glm::quat(Rotation)) * glm::vec4(0.0f, 0.0f, -1.0f, 1.0f);
		}
	};

	struct CameraComponent
	{
		SceneCamera Camera;
		bool FixedAspectRatio = false;

		CameraComponent() = default;
		CameraComponent(const CameraComponent&) = default;
	};

	struct SpriteRendererComponent
	{
		enum RenderType
		{
			Square,
			Circle
		};

		// Common
		RenderType Type = Square;
		glm::vec4 Color{ 1.0f, 1.0f, 1.0f, 1.0f };

		// Square-specific
		std::shared_ptr<Texture2D> Texture;
		float TilingFactor = 1.0f;
		bool  SpriteSheet  = false;
		std::shared_ptr<SubTexture2D> SubTexture;
		glm::vec2 SubTextureCoords     = {  0,  0 };
		glm::vec2 SubTextureCellSize   = { 32, 32 };
		glm::vec2 SubTextureSpriteSize = {  1,  1 };

		// Circle-specific
		float Thickness = 1.0f;
		float Fade      = 0.005f;

		// Animation
		bool     Animated            = false;
		bool     AnimationHorizontal = true;
		float    AnimationSpeedMs    = 30.0f;
		float    AnimationDeltaMs    = 0.0f;
		int      AnimationFrames     = 1;

		void ResetTextureValues()
		{
			Texture              = nullptr;
			TilingFactor         = 1.0f;
			SpriteSheet          = false;
			SubTexture           = nullptr;
			SubTextureCoords     = {  0,  0 };
			SubTextureCellSize   = { 32, 32 };
			SubTextureSpriteSize = {  1,  1 };
		}

		void Animate(Timestep ts)
		{
			if (!Animated || SubTexture == nullptr)
			{
				return;
			}

			AnimationDeltaMs += ts.GetMilliseconds();

			if (AnimationDeltaMs >= AnimationSpeedMs)
			{
				AnimationDeltaMs -= AnimationSpeedMs;

				float& newCoordinate = AnimationHorizontal ? SubTextureCoords.x : SubTextureCoords.y;
				newCoordinate = static_cast<uint32_t>(newCoordinate + 1) % AnimationFrames;

				SubTexture = SubTexture2D::CreateFromCoords(Texture, SubTextureCoords, SubTextureCellSize, SubTextureSpriteSize);
			}
		}

		SpriteRendererComponent() = default;
		SpriteRendererComponent(const SpriteRendererComponent&) = default;
		SpriteRendererComponent(const glm::vec4& color)
			: Color(color) {}
	};

	struct ScriptFieldData
	{
		AtlasFieldType Type        = AtlasFieldType::None;
		bool           Bool        = false;
		int32_t        Int         = 0;
		float          Float       = 0.0f;
		AtlasVec3      Vec3          {};
		std::string    String;
		UUID           EntityID    = UUID::Null;
		std::string    TexturePath;
	};

	class ScriptableEntity;

	struct ScriptComponent
	{
		std::string ScriptName;
		std::unordered_map<std::string, ScriptFieldData> Fields;

		ScriptableEntity* Instance = nullptr;
		std::function<ScriptableEntity*()> InstantiateScript;
		std::function<void(ScriptComponent*)> DestroyScript;

		ScriptComponent() = default;
		ScriptComponent(const ScriptComponent& other)
			: ScriptName(other.ScriptName), Fields(other.Fields)
		{
		}
		ScriptComponent& operator=(const ScriptComponent& other)
		{
			if (this != &other)
			{
				ScriptName        = other.ScriptName;
				Fields            = other.Fields;
				Instance          = nullptr;
				InstantiateScript = nullptr;
				DestroyScript     = nullptr;
			}
			return *this;
		}
		explicit ScriptComponent(const std::string& name)
			: ScriptName(name)
		{
		}
	};

	template<typename... Component>
	struct ComponentGroup
	{
	};

	using AllComponents =
		ComponentGroup<
			TransformComponent,
			CameraComponent,
			SpriteRendererComponent,
			ScriptComponent
		>;
}