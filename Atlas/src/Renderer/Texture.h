#pragma once

namespace Atlas
{
	enum class ImageFormat
	{
		None = 0,

		R8,

		RG16F,

		RGB8,
		RGB16F,
		RGB32F,

		RGBA8,
		RGBA16F,
		RGBA32F
	};

	enum class ResizeFilter
	{
		None = 0,
		Linear,
		Nearest
	};

	enum class Wrap
	{
		None = 0,
		Repeat,
		MirroredRepeat,
		ClampToEdge,
		MirrorClampToEdge,
		ClampToBorder
	};

	struct TextureSpecification
	{
		uint32_t Width  = 1;
		uint32_t Height = 1;
		ImageFormat Format = ImageFormat::RGBA8;
		bool GenerateMips = true;
		bool FlipOnLoad   = true;

		ResizeFilter MagFilter = ResizeFilter::Linear;
		ResizeFilter MinFilter = ResizeFilter::Linear;
		Wrap WrapU = Wrap::Repeat;
		Wrap WrapV = Wrap::Repeat;
		Wrap WrapW = Wrap::Repeat;
	};

	class Texture
	{
	public:
		virtual ~Texture() = default;

		virtual const TextureSpecification&  GetSpecification() const = 0;
		virtual const uint32_t&              GetWidth()         const = 0;
		virtual const uint32_t&              GetHeight()        const = 0;
		virtual const std::filesystem::path& GetPath()          const = 0;
		virtual const uint32_t&              GetBinding()       const = 0;
		virtual const uint32_t&              GetRendererID()    const = 0;

		virtual bool IsLoaded() const = 0;

		virtual bool operator==(const Texture& other) const = 0;
	};

	class Texture2D : public Texture
	{
	public:
		static std::shared_ptr<Texture2D> Create(const TextureSpecification& specification, uint32_t binding, void* data);
		static std::shared_ptr<Texture2D> Create(const TextureSpecification& specification, uint32_t binding, const std::filesystem::path& path);
	};
}
