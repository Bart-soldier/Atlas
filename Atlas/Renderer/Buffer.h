#pragma once

#include <glm/glm.hpp>

namespace Atlas
{
	class VertexBuffer
	{
	public:
		virtual ~VertexBuffer() = default;

		virtual void Bind() const = 0;

		virtual void SetData(const void* data, uint32_t size) = 0;
	};
}