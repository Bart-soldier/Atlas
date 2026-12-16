#include "Atlas/src/atlaspch.h"
#include "Atlas/src/ImGui/ImGuiLayer.h"

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Platform/Vulkan/VulkanImGuiLayer.h"
#include "Atlas/src/Utils/AssetUtils.h"

#include <imgui_internal.h>

//#include <ImGuizmo.h>

namespace Atlas
{
	ImGuiLayer::ColorPalette ImGuiLayer::s_ColorPalette{};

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

		// When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
		ImGuiStyle& style = ImGui::GetStyle();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			style.WindowRounding = 0.0f;
			style.Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		CreateDarkStyle();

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

	void ImGuiLayer::CreateDarkStyle()
	{
		ImGui::StyleColorsDark();
		m_DarkStyle = ImGui::GetStyle();

		// Background
		m_DarkStyle.Colors[ImGuiCol_WindowBg]     = s_ColorPalette.Background60;
		m_DarkStyle.Colors[ImGuiCol_PopupBg]      = s_ColorPalette.Background70;
		m_DarkStyle.Colors[ImGuiCol_Text]         = s_ColorPalette.White;
		m_DarkStyle.Colors[ImGuiCol_TextDisabled] = s_ColorPalette.White;
		m_DarkStyle.Colors[ImGuiCol_Border]       = s_ColorPalette.Background30;

		// Scrollbar
		m_DarkStyle.Colors[ImGuiCol_ScrollbarBg]          = s_ColorPalette.Background60;
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrab]        = s_ColorPalette.Background30;
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = s_ColorPalette.Background20;
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrabActive]  = s_ColorPalette.Background30;

		// Menu Bar
		m_DarkStyle.Colors[ImGuiCol_MenuBarBg] = s_ColorPalette.Background70;

		// Checkmark
		m_DarkStyle.Colors[ImGuiCol_CheckboxSelectedBg] = s_ColorPalette.Background70;
		m_DarkStyle.Colors[ImGuiCol_CheckMark]          = s_ColorPalette.HelperBlue;

		// Window Headers Background
		m_DarkStyle.Colors[ImGuiCol_TitleBg]          = s_ColorPalette.Background40;
		m_DarkStyle.Colors[ImGuiCol_TitleBgActive]    = s_ColorPalette.Background40;
		m_DarkStyle.Colors[ImGuiCol_TitleBgCollapsed] = s_ColorPalette.Background40;

		// Window Headers Tab
		m_DarkStyle.Colors[ImGuiCol_Tab]                = s_ColorPalette.Background40;
		m_DarkStyle.Colors[ImGuiCol_TabHovered]         = s_ColorPalette.Background60;
		m_DarkStyle.Colors[ImGuiCol_TabSelected]        = s_ColorPalette.Background50;
		m_DarkStyle.Colors[ImGuiCol_TabDimmed]          = s_ColorPalette.Background40;
		m_DarkStyle.Colors[ImGuiCol_TabDimmedSelected]  = s_ColorPalette.Background40;

		// Primary Buttons
		m_DarkStyle.Colors[ImGuiCol_Button]        = s_ColorPalette.Background70;
		m_DarkStyle.Colors[ImGuiCol_ButtonHovered] = s_ColorPalette.Background80;
		m_DarkStyle.Colors[ImGuiCol_ButtonActive]  = s_ColorPalette.Background70;

		// Component Headers
		m_DarkStyle.Colors[ImGuiCol_Header]        = s_ColorPalette.Background70;
		m_DarkStyle.Colors[ImGuiCol_HeaderHovered] = s_ColorPalette.Background80;
		m_DarkStyle.Colors[ImGuiCol_HeaderActive]  = s_ColorPalette.Background70;

		// Separators
		m_DarkStyle.Colors[ImGuiCol_Separator]        = s_ColorPalette.Background40;
		m_DarkStyle.Colors[ImGuiCol_SeparatorActive]  = s_ColorPalette.Background60;
		m_DarkStyle.Colors[ImGuiCol_SeparatorHovered] = s_ColorPalette.Background50;

		// Component Content
		m_DarkStyle.Colors[ImGuiCol_FrameBg]        = s_ColorPalette.Background50;
		m_DarkStyle.Colors[ImGuiCol_FrameBgHovered] = s_ColorPalette.Background70;
		m_DarkStyle.Colors[ImGuiCol_FrameBgActive]  = s_ColorPalette.Background50;

		//auto& gizmom_Style.Colors = ImGuizmo::GetStyle().m_Style.Colors;

		//gizmom_Style.Colors[ImGuizmo::TEXT] = ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f }; // White

		//gizmom_Style.Colors[ImGuizmo::DIRECTION_X] = ImVec4{ 0.933f, 0.357f, 0.416f, 1.0f }; // Red
		//gizmom_Style.Colors[ImGuizmo::DIRECTION_Y] = ImVec4{ 0.212f, 0.655f, 0.330f, 1.0f }; // Green
		//gizmom_Style.Colors[ImGuizmo::DIRECTION_Z] = ImVec4{ 0.271f, 0.590f, 0.900f, 1.0f }; // Blue

		//gizmom_Style.Colors[ImGuizmo::PLANE_X] = ImVec4{ 0.933f, 0.357f, 0.416f, 1.0f }; // Red
		//gizmom_Style.Colors[ImGuizmo::PLANE_Y] = ImVec4{ 0.212f, 0.655f, 0.330f, 1.0f }; // Green
		//gizmom_Style.Colors[ImGuizmo::PLANE_Z] = ImVec4{ 0.271f, 0.590f, 0.900f, 1.0f }; // Blue

		//gizmom_Style.Colors[ImGuizmo::SELECTION] = ImVec4{ 0.698f, 0.122f, 0.848f, 1.0f }; // Purple

		//ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;
	}

	void ImGuiLayer::SetStyle(Style style)
	{
		ImGuiStyle& imGuiStyle = ImGui::GetStyle();
		m_Style = style;

		switch (m_Style) {
		case Style::Default:
		case Style::Dark:
			imGuiStyle = m_DarkStyle;
			break;
		}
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
