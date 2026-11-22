#pragma once

#include "Atlas/Core/Base.h"

namespace Atlas
{
	class VertexBuffer
	{
	public:
		virtual ~VertexBuffer() = default;

		virtual void Bind() const = 0;

		virtual void SetData(const void* data, uint32_t size) = 0;

		virtual const uint64_t GetRendererID() const = 0;

		static std::shared_ptr<VertexBuffer> Create(uint32_t size);
		static std::shared_ptr<VertexBuffer> Create(const void* data, uint32_t size);
	};

	class IndexBuffer
	{
	public:
		virtual ~IndexBuffer() = default;

		virtual void Bind()   const = 0;
		virtual void Unbind() const = 0;

		virtual void SetData(const void* data, uint32_t size) = 0;

		virtual const uint32_t GetMaxCount()   const = 0;
		virtual const uint64_t GetRendererID() const = 0;

		static std::shared_ptr<IndexBuffer> Create(uint32_t size);
		static std::shared_ptr<IndexBuffer> Create(const void* data, uint32_t size);
	};
}