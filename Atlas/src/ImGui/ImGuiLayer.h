#pragma once

#include "Atlas/src/Core/Layer.h"

#include "Atlas/src/Events/Event.h"

#include <imgui.h>

namespace Atlas
{
	class ImGuiLayer : public Layer
	{
	public:
		enum class Style
		{
			Default = 0,
			Dark    = 1
		};

		ImGuiLayer();
		~ImGuiLayer() = default;

		void OnAttach()            override;
		void OnDetach()            override;
		void OnEvent(Event& event) override;

		virtual void Begin() {}
		virtual void End  () {}

		void BlockEvents(bool block) { m_BlockEvents = block; }

		void SetStyle(Style style);
		Style GetStyle() { return m_Style; }

		uint32_t GetActiveWidgetID() const;

		static ImGuiLayer* Create();

	protected:
		void CreateDarkStyle();

		bool m_BlockEvents = false;

		Style      m_Style = Style::Dark;
		ImGuiStyle m_DarkStyle;
	};
}
