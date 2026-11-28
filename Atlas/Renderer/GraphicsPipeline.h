#pragma once

#include "Atlas/Renderer/Shader.h"

namespace Atlas
{
	class GraphicsPipeline
	{
	public:
		virtual ~GraphicsPipeline() = default;

		static std::shared_ptr<GraphicsPipeline> Create(const Shader& shader);
	};
}