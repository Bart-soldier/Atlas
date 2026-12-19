#include "Atlas/src/atlaspch.h"
#include "Atlas/src/ImGui/ImGuiLayer.h"

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Platform/Vulkan/VulkanImGuiLayer.h"
#include "Atlas/src/Utils/AssetUtils.h"

#include <imgui_internal.h>

namespace Atlas
{
	ImGuiLayer::ColorPalette ImGuiLayer::s_ColorPalette{};

	ImGuiLayer::ColorPalette ImGuiLayer::s_DarkColorPalette
	{
		.White      = ColorUtils::SRGBToLinear<ImVec4>(1.0f,     1.0f,   1.0f, 1.0f),
		.Black      = ColorUtils::SRGBToLinear<ImVec4>(0.0f,     0.0f,   0.0f, 1.0f),
		.Purple     = ColorUtils::SRGBToLinear<ImVec4>(0.698f, 0.122f, 0.848f, 1.0f),
		.HelperBlue = ColorUtils::SRGBToLinear<ImVec4>(0.271f, 0.590f, 0.900f, 1.0f),
		.Disabled   = ColorUtils::SRGBToLinear<ImVec4>(0.761f, 0.761f, 0.761f, 1.0f),

		.Background20 = ColorUtils::SRGBToLinear<ImVec4>(0.682f, 0.706f, 0.725f, 1.0f),
		.Background30 = ColorUtils::SRGBToLinear<ImVec4>(0.416f, 0.440f, 0.459f, 1.0f),
		.Background40 = ColorUtils::SRGBToLinear<ImVec4>(0.274f, 0.298f, 0.318f, 1.0f),
		.Background50 = ColorUtils::SRGBToLinear<ImVec4>(0.204f, 0.227f, 0.247f, 1.0f),
		.Background60 = ColorUtils::SRGBToLinear<ImVec4>(0.165f, 0.188f, 0.208f, 1.0f),
		.Background70 = ColorUtils::SRGBToLinear<ImVec4>(0.130f, 0.153f, 0.173f, 1.0f),
		.Background80 = ColorUtils::SRGBToLinear<ImVec4>(0.090f, 0.114f, 0.133f, 1.0f),

		.Red     = ColorUtils::SRGBToLinear<ImVec4>(0.933f, 0.357f, 0.416f, 1.0f),
		.RedDark = ColorUtils::SRGBToLinear<ImVec4>(0.569f, 0.220f, 0.231f, 1.0f),

		.Green     = ColorUtils::SRGBToLinear<ImVec4>(0.212f, 0.655f, 0.330f, 1.0f),
		.GreenDark = ColorUtils::SRGBToLinear<ImVec4>(0.137f, 0.431f, 0.220f, 1.0f),

		.Blue     = ColorUtils::SRGBToLinear<ImVec4>(0.271f, 0.590f, 0.900f, 1.0f),
		.BlueDark = ColorUtils::SRGBToLinear<ImVec4>(0.180f, 0.384f, 0.588f, 1.0f)
	};

	ImGuiLayer::ImGuiLayer()
		: Layer("ImGuiLayer")
	{}

	void ImGuiLayer::OnAttach()
	{
		// Setup Dear ImGui context
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;       // Enable Keyboard Controls
		//io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;           // Enable Docking
		//io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;         // Enable Multi-Viewport / Platform Windows
		//io.ConfigFlags |= ImGuiConfigFlags_ViewportsNoTaskBarIcons;
		//io.ConfigFlags |= ImGuiConfigFlags_ViewportsNoMerge;

		                 io.Fonts->AddFontFromFileTTF(AssetUtils::ResolveEngineAssetPath("fonts/opensans/OpenSans-Bold.ttf")   .string().c_str(), 18.0f);
		io.FontDefault = io.Fonts->AddFontFromFileTTF(AssetUtils::ResolveEngineAssetPath("fonts/opensans/OpenSans-Regular.ttf").string().c_str(), 18.0f);

		m_ImGuiStyle    = &ImGui   ::GetStyle();
		m_ImGuizmoStyle = &ImGuizmo::GetStyle();

		// When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			m_ImGuiStyle->WindowRounding = 0.0f;
			m_ImGuiStyle->Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		SetStyle(m_Style);
	}

	void ImGuiLayer::OnDetach()
	{
		if (ImGui::GetCurrentContext() != nullptr)
		{
			ImGui::DestroyContext();
		}
	}

	void ImGuiLayer::OnEvent(Event& event)
	{
		if (m_BlockEvents)
		{
			ImGuiIO& io = ImGui::GetIO();
			event.Handled |= event.IsInCategory(EventCategoryMouse)    & io.WantCaptureMouse;
			event.Handled |= event.IsInCategory(EventCategoryKeyboard) & io.WantCaptureKeyboard;
		}
	}

	void ImGuiLayer::UpdateStyle()
	{
		ImGui::StyleColorsDark();

		// Background
		m_ImGuiStyle->Colors[ImGuiCol_WindowBg]     = s_ColorPalette.Background60;
		m_ImGuiStyle->Colors[ImGuiCol_PopupBg]      = s_ColorPalette.Background70;
		m_ImGuiStyle->Colors[ImGuiCol_Text]         = s_ColorPalette.White;
		m_ImGuiStyle->Colors[ImGuiCol_TextDisabled] = s_ColorPalette.Disabled;
		m_ImGuiStyle->Colors[ImGuiCol_Border]       = s_ColorPalette.Background30;

		// Scrollbar
		m_ImGuiStyle->Colors[ImGuiCol_ScrollbarBg]          = s_ColorPalette.Background60;
		m_ImGuiStyle->Colors[ImGuiCol_ScrollbarGrab]        = s_ColorPalette.Background30;
		m_ImGuiStyle->Colors[ImGuiCol_ScrollbarGrabHovered] = s_ColorPalette.Background20;
		m_ImGuiStyle->Colors[ImGuiCol_ScrollbarGrabActive]  = s_ColorPalette.Background30;

		// Menu Bar
		m_ImGuiStyle->Colors[ImGuiCol_MenuBarBg] = s_ColorPalette.Background70;

		// Checkmark
		m_ImGuiStyle->Colors[ImGuiCol_CheckboxSelectedBg] = s_ColorPalette.Background70;
		m_ImGuiStyle->Colors[ImGuiCol_CheckMark]          = s_ColorPalette.HelperBlue;

		// Window Headers Background
		m_ImGuiStyle->Colors[ImGuiCol_TitleBg]          = s_ColorPalette.Background40;
		m_ImGuiStyle->Colors[ImGuiCol_TitleBgActive]    = s_ColorPalette.Background40;
		m_ImGuiStyle->Colors[ImGuiCol_TitleBgCollapsed] = s_ColorPalette.Background40;

		// Window Headers Tab
		m_ImGuiStyle->Colors[ImGuiCol_Tab]                = s_ColorPalette.Background40;
		m_ImGuiStyle->Colors[ImGuiCol_TabHovered]         = s_ColorPalette.Background60;
		m_ImGuiStyle->Colors[ImGuiCol_TabSelected]        = s_ColorPalette.Background50;
		m_ImGuiStyle->Colors[ImGuiCol_TabDimmed]          = s_ColorPalette.Background40;
		m_ImGuiStyle->Colors[ImGuiCol_TabDimmedSelected]  = s_ColorPalette.Background40;

		// Primary Buttons
		m_ImGuiStyle->Colors[ImGuiCol_Button]        = s_ColorPalette.Background70;
		m_ImGuiStyle->Colors[ImGuiCol_ButtonHovered] = s_ColorPalette.Background80;
		m_ImGuiStyle->Colors[ImGuiCol_ButtonActive]  = s_ColorPalette.Background70;

		// Component Headers
		m_ImGuiStyle->Colors[ImGuiCol_Header]        = s_ColorPalette.Background70;
		m_ImGuiStyle->Colors[ImGuiCol_HeaderHovered] = s_ColorPalette.Background80;
		m_ImGuiStyle->Colors[ImGuiCol_HeaderActive]  = s_ColorPalette.Background70;

		// Separators
		m_ImGuiStyle->Colors[ImGuiCol_Separator]        = s_ColorPalette.Background40;
		m_ImGuiStyle->Colors[ImGuiCol_SeparatorActive]  = s_ColorPalette.Background60;
		m_ImGuiStyle->Colors[ImGuiCol_SeparatorHovered] = s_ColorPalette.Background50;

		// Component Content
		m_ImGuiStyle->Colors[ImGuiCol_FrameBg]        = s_ColorPalette.Background50;
		m_ImGuiStyle->Colors[ImGuiCol_FrameBgHovered] = s_ColorPalette.Background70;
		m_ImGuiStyle->Colors[ImGuiCol_FrameBgActive]  = s_ColorPalette.Background50;

		m_ImGuizmoStyle->Colors[ImGuizmo::TEXT]      = s_ColorPalette.White;
		m_ImGuizmoStyle->Colors[ImGuizmo::SELECTION] = s_ColorPalette.Purple;

		m_ImGuizmoStyle->Colors[ImGuizmo::DIRECTION_X] = s_ColorPalette.Red;
		m_ImGuizmoStyle->Colors[ImGuizmo::DIRECTION_Y] = s_ColorPalette.Green;
		m_ImGuizmoStyle->Colors[ImGuizmo::DIRECTION_Z] = s_ColorPalette.Blue;

		m_ImGuizmoStyle->Colors[ImGuizmo::PLANE_X] = s_ColorPalette.Red;
		m_ImGuizmoStyle->Colors[ImGuizmo::PLANE_Y] = s_ColorPalette.Green;
		m_ImGuizmoStyle->Colors[ImGuizmo::PLANE_Z] = s_ColorPalette.Blue;

		m_ImGuizmoStyle->HatchedAxisLineThickness = 0.0f;
	}

	void ImGuiLayer::SetStyle(Style style)
	{
		m_Style = style;

		switch (m_Style) {
		case Style::Default:
		case Style::Dark:
			s_ColorPalette = s_DarkColorPalette;
			break;
		}

		UpdateStyle();
	}

	uint32_t ImGuiLayer::GetActiveWidgetID() const
	{
		return GImGui->ActiveId;
	}

	ImGuiLayer* ImGuiLayer::Create()
	{
		switch (Renderer::GetAPI())
		{
		case Renderer::API::None:
			assert(false);
			return nullptr;
		case Renderer::API::Vulkan:
			return new VulkanImGuiLayer();
		}

		assert(false);
		return nullptr;
	}
}
