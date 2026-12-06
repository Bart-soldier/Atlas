#pragma once

#include "Atlas/src/Core/Layer.h"

#include "Atlas/src/Events/Event.h"

namespace Atlas
{
	class ImGuiLayer : public Layer
	{
	public:
		ImGuiLayer();
		~ImGuiLayer() = default;

		void OnAttach()            override;
		void OnDetach()            override;
		void OnEvent(Event& event) override;

		virtual void Begin() {}
		virtual void End  () {}

		void BlockEvents(bool block) { m_BlockEvents = block; }

		void SetDarkThemeColors();

		uint32_t GetActiveWidgetID() const;

		static ImGuiLayer* Create();

	protected:
		bool m_BlockEvents = false;
	};
}
