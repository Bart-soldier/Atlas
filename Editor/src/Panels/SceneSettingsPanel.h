#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Scene/Scene.h"

namespace Atlas
{
	class SceneSettingsPanel
	{
	public:
		SceneSettingsPanel() = default;
		SceneSettingsPanel(const std::shared_ptr<Scene>& context);

		void SetContext(const std::shared_ptr<Scene>& context);

		void OnImGuiRender();

	private:
		void DrawPrimaryCameraSelection();
		void DrawGraphicsSettings();

		std::shared_ptr<Scene> m_Context;
		//bool m_GammaCorrection = true;
	};
}
