#pragma once

#include "Atlas/src/Core/Base.h"

namespace Atlas
{
	enum class FramebufferTextureFormat
	{
		None = 0,

		// Color
		RGBA8,
		RGBA16,
		RGBA16F,
		RED32I,
		RED32F,

		// Depth/stencil
		DEPTH24_STENCIL8,
		DEPTH32F_STENCIL8,

		// Depth
		DEPTH32F
	};

	enum class FramebufferUsageBits : uint32_t
	{
		None         = 0x00000000,
		TRANSFER_SRC = 0x00000001,
		TRANSFER_DST = 0x00000002,
		SAMPLED      = 0x00000004,
	};

	constexpr FramebufferUsageBits operator|(FramebufferUsageBits a, FramebufferUsageBits b) noexcept
	{
		return static_cast<FramebufferUsageBits>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
	}

	constexpr FramebufferUsageBits operator&(FramebufferUsageBits a, FramebufferUsageBits b) noexcept
	{
		return static_cast<FramebufferUsageBits>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
	}

	struct FramebufferTextureSpecification
	{
		FramebufferTextureSpecification(
			FramebufferTextureFormat format           = FramebufferTextureFormat::None,
			glm::vec4                clear            = glm::vec4(0.0f),
			FramebufferUsageBits     usage            = FramebufferUsageBits::None,
			bool                     CPUReadable      = false,
			bool                     ImGuiPresentable = false)
			: TextureFormat(format),
			  TextureClear(clear),
			  TextureUsage(usage),
			  CPUReadable(CPUReadable),
			  ImGuiPresentable(ImGuiPresentable)
		{}

		FramebufferTextureFormat TextureFormat    = FramebufferTextureFormat::None;
		glm::vec4                TextureClear     = glm::vec4(0.0f);
		FramebufferUsageBits     TextureUsage     = FramebufferUsageBits::None;
		bool                     CPUReadable      = false;
		bool                     ImGuiPresentable = false;
	};

	struct FramebufferAttachmentSpecification
	{
		FramebufferAttachmentSpecification() = default;
		FramebufferAttachmentSpecification(std::initializer_list<FramebufferTextureSpecification> attachments)
			: Attachments(attachments) {}

		std::vector<FramebufferTextureSpecification> Attachments;
	};

	struct FramebufferSpecification
	{
		uint32_t Width   = 0;
		uint32_t Height  = 0;
		uint32_t Samples = 1;
		FramebufferAttachmentSpecification Attachments;
	};

	class Framebuffer
	{
	public:
		using PixelValue = std::variant<
			std::monostate,
			std::array<uint8_t,  4>,         // RGBA8
			std::array<uint16_t, 4>,         // RGBA16, RGBA16F
			int32_t,                         // RED32I
			float,                           // RED32F, DEPTH32F
			std::pair<uint32_t, uint8_t>,    // DEPTH24_STENCIL8  -> {depth24,  stencil8}
			std::pair<float,    uint8_t>     // DEPTH32F_STENCIL8 -> {depth32f, stencil8}
		>;

		virtual ~Framebuffer() = default;

		virtual void Resize(uint32_t width, uint32_t height) = 0;

		virtual void RequestPixelRead(uint32_t attachmentIndex, int x, int y, std::function<void(const PixelValue&)> callback = nullptr) = 0;

		//virtual void CopyColor(Ref<Framebuffer> framebuffer) = 0;
		//virtual void CopyDepth(Ref<Framebuffer> framebuffer) = 0;
		//virtual void ClearAttachment(uint32_t attachmentIndex, int value) = 0;

		//virtual void EnableColorAttachment(uint32_t attachmentIndex)                           = 0;
		//virtual void EnableColorAttachments(std::initializer_list<uint32_t> attachmentIndices) = 0;
		//virtual void EnableAllColorAttachments()                                               = 0;

		virtual void EnableAllAttachments()  = 0;
		virtual void DisableAllAttachments() = 0;

		//virtual uint32_t GetRendererID() const = 0;
		virtual void* GetColorAttachmentRendererID(uint32_t index = 0) = 0;
		//virtual uint32_t GetDepthAttachmentRendererID() const = 0;

		virtual const FramebufferSpecification& GetSpecification() const = 0;

		static std::shared_ptr<Framebuffer> Create(const FramebufferSpecification& spec);

	protected:
		template <typename Fn>
		static std::function<void(const PixelValue&)> MakeCallback(Fn&& fn)
		{
			return [callback = std::forward<Fn>(fn)](const PixelValue& pixel)
			{
				std::visit([&](const auto& value)
				{
					using T = std::decay_t<decltype(value)>;
					if constexpr (std::is_invocable_v<Fn, T>)
					{
						callback(value);
					}
				}, pixel);
			};
		}
	};
}
