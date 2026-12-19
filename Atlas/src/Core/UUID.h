#pragma once

#include <cstdint>
#include <functional>

namespace Atlas
{
	class UUID
	{
	public:
		static const UUID Null;

		UUID();
		UUID(uint64_t uuid);
		UUID(const UUID&) = default;

		         operator uint64_t() const { return m_UUID; }
		explicit operator bool()     const { return m_UUID != 0; }

		bool operator==(const UUID&) const = default;

	private:
		uint64_t m_UUID;
	};
}

namespace std
{
	template <typename T> struct hash;

	template<>
	struct hash<Atlas::UUID>
	{
		std::size_t operator()(const Atlas::UUID& uuid) const noexcept
		{
			return std::hash<uint64_t>{}(static_cast<uint64_t>(uuid));
		}
	};
}