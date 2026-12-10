#pragma once

#include "Atlas/src/Renderer/UniformBuffer.h"
#include "Atlas/src/Renderer/Texture.h"

namespace Atlas
{
	class Descriptor
	{
	public:
		virtual ~Descriptor() = default;

		virtual void UpdateTextureSlot(uint32_t frameIndex, uint32_t slot, const std::shared_ptr<Texture2D>& texture) = 0;

		static std::shared_ptr<Descriptor> Create(
			const std::vector<std::shared_ptr<UniformBuffer>>& uniformBuffers,
			const std::vector<std::shared_ptr<Texture2D>>& textures);
	};
}