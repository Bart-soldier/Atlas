#pragma once

#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Core/Window.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace Atlas
{
	class WindowsWindow : public Window
	{
	public:
		WindowsWindow(const WindowProps& props);
		virtual ~WindowsWindow();

		void OnUpdate() override;

		uint32_t CreateWindowSurface(void* instance, void* surface) const override;

		uint32_t      GetWidth()        const override { return m_Data.Width;  }
		uint32_t      GetHeight()       const override { return m_Data.Height; }
		std::string   GetTitle()        const override { return m_Data.Title;  }
		virtual void* GetNativeWindow() const override { return m_Window;      }
		virtual std::vector<const char*> GetRequiredInstanceExtensions() const override;
		virtual std::pair<int, int>      GetFramebufferSize()            const override;

		void SetEventCallback(const EventCallbackFn& callback) override { m_Data.EventCallback = callback; }
		void SetSecondaryTitle(const std::string title) override;
		void SetVSync(bool enabled) override;
		bool IsVSync() const override;

	private:
		virtual void Init(const WindowProps& props);
		virtual void Shutdown();

		GLFWwindow* m_Window;

		struct WindowData
		{
			std::string Title;
			uint32_t Width, Height;
			int posX, posY;
			bool VSync;

			EventCallbackFn EventCallback;
		};

		WindowData m_Data;
	};
}