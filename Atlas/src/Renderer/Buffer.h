#pragma once

namespace Atlas
{
	enum class DataType
	{
		None   = 0,
		Float  = 1,
		Float2 = 2,
		Float3 = 3,
		Float4 = 4,
		Mat3   = 5,
		Mat4   = 6,
		UInt   = 7,
		Int    = 8,
		Int2   = 9,
		Int3   = 10,
		Int4   = 11,
		Bool   = 12
	};

	inline uint32_t DataTypeSize(DataType type)
	{
		switch (type)
		{
		case DataType::Float:  return 4;
		case DataType::Float2: return 4 * 2;
		case DataType::Float3: return 4 * 3;
		case DataType::Float4: return 4 * 4;
		case DataType::Mat3:   return 4 * 3 * 3;
		case DataType::Mat4:   return 4 * 4 * 4;
		case DataType::UInt:   return 4;
		case DataType::Int:    return 4;
		case DataType::Int2:   return 4 * 2;
		case DataType::Int3:   return 4 * 3;
		case DataType::Int4:   return 4 * 4;
		case DataType::Bool:   return 1;
		}

		ATLAS_CORE_ASSERT(false, "Unknown DataType!");
		return 0;
	}

	inline uint32_t DataTypeCount(DataType type)
	{
		switch (type)
		{
		case DataType::Float:   return 1;
		case DataType::Float2:  return 2;
		case DataType::Float3:  return 3;
		case DataType::Float4:  return 4;
		case DataType::Mat3:    return 3;
		case DataType::Mat4:    return 4;
		case DataType::UInt:    return 1;
		case DataType::Int:     return 1;
		case DataType::Int2:    return 2;
		case DataType::Int3:    return 3;
		case DataType::Int4:    return 4;
		case DataType::Bool:    return 1;
		}

		ATLAS_CORE_ASSERT(false, "Unknown DataType!");
		return 0;
	}

	struct BufferElement
	{
		std::string    Name;
		DataType Type;
		uint32_t       Size;
		size_t         Offset;
		bool           Normalized;

		BufferElement() = default;

		BufferElement(DataType type, const std::string& name, bool normalized = false)
			: Name(name), Type(type), Size(DataTypeSize(type)), Offset(0), Normalized(normalized)
		{
		}

		uint32_t GetComponentCount() const { return DataTypeCount(Type); }
	};

	class BufferLayout
	{
	public:
		BufferLayout() {}

		BufferLayout(const std::initializer_list<BufferElement>& elements)
			: m_Elements(elements)
		{
			CalculateOffsetAndStride();
		}

		const std::vector<BufferElement>& GetElements() const { return m_Elements; }
		      uint32_t                    GetStride()   const { return m_Stride; }

		std::vector<BufferElement>::iterator begin() { return m_Elements.begin(); }
		std::vector<BufferElement>::iterator end()   { return m_Elements.end(); }
		std::vector<BufferElement>::const_iterator begin() const { return m_Elements.begin(); }
		std::vector<BufferElement>::const_iterator end()   const { return m_Elements.end(); }

	private:
		void CalculateOffsetAndStride()
		{
			size_t offset = 0;
			m_Stride = 0;

			for (auto& element : m_Elements)
			{
				element.Offset = offset;
				offset   += element.Size;
				m_Stride += element.Size;
			}
		}

		std::vector<BufferElement> m_Elements;
		uint32_t m_Stride = 0;
	};

	class VertexBuffer
	{
	public:
		virtual ~VertexBuffer() = default;

		virtual void Bind() const = 0;

		virtual void SetData(const void* data, uint32_t size) = 0;

		virtual const BufferLayout& GetLayout() const = 0;
		virtual void SetLayout(const BufferLayout& layout) = 0;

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

		static std::shared_ptr<IndexBuffer> Create(uint32_t size);
		static std::shared_ptr<IndexBuffer> Create(const void* data, uint32_t size);
	};
}