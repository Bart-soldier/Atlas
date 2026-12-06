#include "Atlas/src/Core/Window.h"

#include "Atlas/src/Platform/Windows/WindowsWindow.h"

namespace Atlas
{
	std::unique_ptr<Window> Window::Create(const WindowProps& props)
	{
		return std::make_unique<WindowsWindow>(props);
	}
}