#pragma once

#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Events/Event.h"

namespace Atlas
{
	struct WindowProps
	{
		std::string Title;
		uint32_t Width;
		uint32_t Height;

		WindowProps(const std::string& title = "Atlas Engine",
			uint32_t width  = 1920,
			uint32_t height = 1080)
			: Title(title), Width(width), Height(height)
		{}
	};

	class Window
	{
	public:
		using EventCallbackFn = std::function<void(Event&)>;

		virtual ~Window() = default;

		virtual void OnUpdate() = 0;

		virtual uint32_t CreateWindowSurface(void* instance, void* surface) const = 0;

		virtual uint32_t    GetWidth()        const = 0;
		virtual uint32_t    GetHeight()       const = 0;
		virtual std::string GetTitle()        const = 0;
		virtual void*       GetNativeWindow() const = 0;
		virtual std::vector<const char*> GetRequiredInstanceExtensions() const = 0;
		virtual std::pair<int, int>      GetFramebufferSize()            const = 0;

		virtual void SetEventCallback(const EventCallbackFn& callback) = 0;
		virtual void SetSecondaryTitle(const std::string title) = 0;
		virtual void SetVSync(bool enabled) = 0;
		virtual bool IsVSync() const = 0;

		static std::unique_ptr<Window> Create(const WindowProps& props = WindowProps());
	};
}