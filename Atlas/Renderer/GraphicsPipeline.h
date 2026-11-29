#pragma once

#include "Atlas/Renderer/Shader.h"
#include "Atlas/Renderer/Descriptor.h"

namespace Atlas
{
	class GraphicsPipeline
	{
	public:
		virtual ~GraphicsPipeline() = default;

		static std::shared_ptr<GraphicsPipeline> Create(const Shader& shader, const Descriptor& descriptor);
	};
}