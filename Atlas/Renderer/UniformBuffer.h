#pragma once

#include "Atlas/Core/Base.h"

namespace Atlas
{
	class UniformBuffer
	{
	public:
		virtual ~UniformBuffer() = default;

		virtual uint32_t GetSize() const = 0;
		virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;

		static std::shared_ptr<UniformBuffer> Create(uint32_t size, uint32_t binding);
	};
}