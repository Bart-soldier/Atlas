#pragma once

#include <memory>

namespace Atlas
{
	class GraphicsContext
	{
	public:
		virtual ~GraphicsContext() = default;

		virtual void Init() = 0;

		static std::unique_ptr<GraphicsContext> Create(void* window);
	};
}