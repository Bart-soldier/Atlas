#pragma once

#include "Atlas/src/Core/Layer.h"
#include "Atlas/src/Events/Event.h"
#include "Atlas/src/Utils/ColorUtils.h"

#include <imgui.h>
#include <ImGuizmo.h>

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

		struct ColorPalette
		{
			ImVec4 White;
			ImVec4 Black;
			ImVec4 Purple;
			ImVec4 HelperBlue;
			ImVec4 Disabled;

			ImVec4 Background20;
			ImVec4 Background30;
			ImVec4 Background40;
			ImVec4 Background50;
			ImVec4 Background60;
			ImVec4 Background70;
			ImVec4 Background80;

			ImVec4 Red;
			ImVec4 RedDark;

			ImVec4 Green;
			ImVec4 GreenDark;

			ImVec4 Blue;
			ImVec4 BlueDark;
		};

		ImGuiLayer();
		~ImGuiLayer() = default;

		void OnAttach()            override;
		void OnDetach()            override;
		void OnEvent(Event& event) override;

		virtual void Begin() {}
		virtual void End  () {}

		void BlockEvents(bool block) { m_BlockEvents = block; }

		void  SetStyle(Style style);
		const Style& GetStyle() const { return m_Style; }

		static const ColorPalette& GetColorPalette() { return s_ColorPalette; }

		uint32_t GetActiveWidgetID() const;

		static ImGuiLayer* Create();

	protected:
		void UpdateStyle();

		bool m_BlockEvents = false;

		Style            m_Style         = Style::Dark;
		ImGuiStyle*      m_ImGuiStyle    = nullptr;
		ImGuizmo::Style* m_ImGuizmoStyle = nullptr;

		static ColorPalette s_ColorPalette;
		static ColorPalette s_DarkColorPalette;
	};
}
