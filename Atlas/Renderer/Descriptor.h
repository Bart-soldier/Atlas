#pragma once

#include "Atlas/Renderer/UniformBuffer.h"
#include "Atlas/Renderer/Texture.h"

namespace Atlas
{
	class Descriptor
	{
	public:
		virtual ~Descriptor() = default;

		static std::shared_ptr<Descriptor> Create(
			const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
			const std::vector<std::shared_ptr<Texture>>& textures);
	};
}