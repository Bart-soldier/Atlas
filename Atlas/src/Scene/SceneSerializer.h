#pragma once

#include "Atlas/src/Scene/Scene.h"

namespace Atlas
{
	class SceneSerializer
	{
	public:
		SceneSerializer(const std::shared_ptr<Scene>& scene);

		void Serialize       (const std::filesystem::path& path);
		void SerializeRuntime(const std::filesystem::path& path);

		bool Deserialize       (const std::filesystem::path& path);
		bool DeserializeRuntime(const std::filesystem::path& path);

	private:
		std::shared_ptr<Scene> m_Scene;
	};
}
