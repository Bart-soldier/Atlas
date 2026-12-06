#pragma once

#include <glm/glm.hpp>

#include "Atlas/src/Core/KeyCodes.h"
#include "Atlas/src/Core/MouseCodes.h"

namespace Atlas
{
	class Input
	{
	public:
		static bool IsKeyPressed        (KeyCode key);
		static bool IsMouseButtonPressed(MouseCode button);

		static glm::vec2 GetMousePosition();
		static float     GetMouseX();
		static float     GetMouseY();
	};
}