#pragma once

#include "Atlas/src/Core/Layer.h"
#include "Atlas/src/Events/Event.h"
#include "Atlas/src/Utils/ColorUtils.h"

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

		struct ColorPalette
		{
			ImVec4 White      = ColorUtils::SRGBToLinear<ImVec4>(1.0f,   1.0f,   1.0f,   1.0f);
			ImVec4 Black      = ColorUtils::SRGBToLinear<ImVec4>(0.0f,   0.0f,   0.0f,   1.0f);
			ImVec4 HelperBlue = ColorUtils::SRGBToLinear<ImVec4>(0.271f, 0.590f, 0.900f, 1.0f);

			ImVec4 Background20 = ColorUtils::SRGBToLinear<ImVec4>(0.682f, 0.706f, 0.725f, 1.0f);
			ImVec4 Background30 = ColorUtils::SRGBToLinear<ImVec4>(0.416f, 0.440f, 0.459f, 1.0f);
			ImVec4 Background40 = ColorUtils::SRGBToLinear<ImVec4>(0.274f, 0.298f, 0.318f, 1.0f);
			ImVec4 Background50 = ColorUtils::SRGBToLinear<ImVec4>(0.204f, 0.227f, 0.247f, 1.0f);
			ImVec4 Background60 = ColorUtils::SRGBToLinear<ImVec4>(0.165f, 0.188f, 0.208f, 1.0f);
			ImVec4 Background70 = ColorUtils::SRGBToLinear<ImVec4>(0.130f, 0.153f, 0.173f, 1.0f);
			ImVec4 Background80 = ColorUtils::SRGBToLinear<ImVec4>(0.090f, 0.114f, 0.133f, 1.0f);

			ImVec4 Red     = ColorUtils::SRGBToLinear<ImVec4>(0.933f, 0.357f, 0.416f, 1.0f);
			ImVec4 RedDark = ColorUtils::SRGBToLinear<ImVec4>(0.569f, 0.220f, 0.231f, 1.0f);

			ImVec4 Green     = ColorUtils::SRGBToLinear<ImVec4>(0.212f, 0.655f, 0.330f, 1.0f);
			ImVec4 GreenDark = ColorUtils::SRGBToLinear<ImVec4>(0.137f, 0.431f, 0.220f, 1.0f);

			ImVec4 Blue     = ColorUtils::SRGBToLinear<ImVec4>(0.271f, 0.590f, 0.900f, 1.0f);
			ImVec4 BlueDark = ColorUtils::SRGBToLinear<ImVec4>(0.180f, 0.384f, 0.588f, 1.0f);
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
		void CreateDarkStyle();

		bool m_BlockEvents = false;

		Style      m_Style = Style::Dark;
		ImGuiStyle m_DarkStyle;

		static ColorPalette s_ColorPalette;
	};
}
