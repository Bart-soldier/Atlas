#pragma once

#include "Atlas/src/Renderer/Texture.h"

namespace Atlas
{
	class ImGuiImage
	{
	public:
		virtual ~ImGuiImage() = default;

		virtual bool IsLoaded() const = 0;

		virtual       std::shared_ptr<Texture2D> GetTexture()    const = 0;
		virtual const uint64_t&                  GetHandle()     const = 0;

		virtual uint32_t GetRendererID() const = 0;
		virtual uint32_t GetWidth()      const = 0;
		virtual uint32_t GetHeight()     const = 0;

		static std::shared_ptr<ImGuiImage> Create(const std::filesystem::path& path, bool sprite = false);
		static std::shared_ptr<ImGuiImage> Create(const std::shared_ptr<Texture2D>& texture);
	};
}