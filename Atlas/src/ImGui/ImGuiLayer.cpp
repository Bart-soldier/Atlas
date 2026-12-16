#include "Atlas/src/atlaspch.h"
#include "Atlas/src/ImGui/ImGuiLayer.h"

#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Platform/Vulkan/VulkanImGuiLayer.h"

#include <imgui_internal.h>

//#include <ImGuizmo.h>

namespace Atlas
{
	namespace Utils
	{
		inline float SrgbToLinearChannel(float value)
		{
			// IEC 61966-2-1 values
			if (value <= 0.04045f)
			{
				return value / 12.92f;
			}
			return std::pow((value + 0.055f) / 1.055f, 2.4f);
		}

		inline ImVec4 SrgbToLinear(const ImVec4& color)
		{
			return ImVec4{
				SrgbToLinearChannel(color.x),
				SrgbToLinearChannel(color.y),
				SrgbToLinearChannel(color.z),
				color.w
			};
		}
	}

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

		//io.Fonts->AddFontFromFileTTF("assets/fonts/opensans/OpenSans-Bold.ttf", 18.0f);
		//io.FontDefault = io.Fonts->AddFontFromFileTTF("assets/fonts/opensans/OpenSans-Regular.ttf", 18.0f);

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
		m_DarkStyle.Colors[ImGuiCol_WindowBg]     = Utils::SrgbToLinear(ImVec4 { 0.165f, 0.188f, 0.208f, 1.0f }); // BG60
		m_DarkStyle.Colors[ImGuiCol_PopupBg]      = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70
		m_DarkStyle.Colors[ImGuiCol_Text]         = Utils::SrgbToLinear(ImVec4 { 1.0f  , 1.0f  , 1.0f  , 1.0f }); // White
		m_DarkStyle.Colors[ImGuiCol_TextDisabled] = Utils::SrgbToLinear(ImVec4 { 0.522f, 0.600f, 0.679f, 1.0f }); // White
		m_DarkStyle.Colors[ImGuiCol_Border]       = Utils::SrgbToLinear(ImVec4 { 0.416f, 0.440f, 0.459f, 1.0f }); // BG30

		// Scrollbar
		m_DarkStyle.Colors[ImGuiCol_ScrollbarBg]          = Utils::SrgbToLinear(ImVec4 { 0.165f, 0.188f, 0.208f, 1.0f }); // BG60
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrab]        = Utils::SrgbToLinear(ImVec4 { 0.416f, 0.440f, 0.459f, 1.0f }); // BG30
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = Utils::SrgbToLinear(ImVec4 { 0.682f, 0.706f, 0.725f, 1.0f }); // BG20
		m_DarkStyle.Colors[ImGuiCol_ScrollbarGrabActive]  = Utils::SrgbToLinear(ImVec4 { 0.416f, 0.440f, 0.459f, 1.0f }); // BG30

		// Menu Bar
		m_DarkStyle.Colors[ImGuiCol_MenuBarBg] = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70

		// Checkmark
		m_DarkStyle.Colors[ImGuiCol_CheckMark] = Utils::SrgbToLinear(ImVec4 { 0.271f, 0.590f, 0.900f, 1.0f }); // Helper Blue

		// Window Headers Background
		m_DarkStyle.Colors[ImGuiCol_TitleBg]          = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40
		m_DarkStyle.Colors[ImGuiCol_TitleBgActive]    = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40
		m_DarkStyle.Colors[ImGuiCol_TitleBgCollapsed] = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40

		// Window Headers Tab
		m_DarkStyle.Colors[ImGuiCol_Tab]                = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40
		m_DarkStyle.Colors[ImGuiCol_TabHovered]         = Utils::SrgbToLinear(ImVec4 { 0.165f, 0.188f, 0.208f, 1.0f }); // BG60
		m_DarkStyle.Colors[ImGuiCol_TabSelected]        = Utils::SrgbToLinear(ImVec4 { 0.204f, 0.227f, 0.247f, 1.0f }); // BG50
		m_DarkStyle.Colors[ImGuiCol_TabDimmed]          = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40
		m_DarkStyle.Colors[ImGuiCol_TabDimmedSelected]  = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40

		// Primary Buttons
		m_DarkStyle.Colors[ImGuiCol_Button]        = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70
		m_DarkStyle.Colors[ImGuiCol_ButtonHovered] = Utils::SrgbToLinear(ImVec4 { 0.090f, 0.114f, 0.133f, 1.0f }); // BG80
		m_DarkStyle.Colors[ImGuiCol_ButtonActive]  = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70

		// Component Headers
		m_DarkStyle.Colors[ImGuiCol_Header]        = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70
		m_DarkStyle.Colors[ImGuiCol_HeaderHovered] = Utils::SrgbToLinear(ImVec4 { 0.090f, 0.114f, 0.133f, 1.0f }); // BG80
		m_DarkStyle.Colors[ImGuiCol_HeaderActive]  = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70

		// Separators
		m_DarkStyle.Colors[ImGuiCol_Separator]        = Utils::SrgbToLinear(ImVec4 { 0.274f, 0.298f, 0.318f, 1.0f }); // BG40
		m_DarkStyle.Colors[ImGuiCol_SeparatorActive]  = Utils::SrgbToLinear(ImVec4 { 0.165f, 0.188f, 0.208f, 1.0f }); // BG60
		m_DarkStyle.Colors[ImGuiCol_SeparatorHovered] = Utils::SrgbToLinear(ImVec4 { 0.204f, 0.227f, 0.247f, 1.0f }); // BG50

		// Component Content
		m_DarkStyle.Colors[ImGuiCol_FrameBg]        = Utils::SrgbToLinear(ImVec4 { 0.204f, 0.227f, 0.247f, 1.0f }); // BG50
		m_DarkStyle.Colors[ImGuiCol_FrameBgHovered] = Utils::SrgbToLinear(ImVec4 { 0.130f, 0.153f, 0.173f, 1.0f }); // BG70
		m_DarkStyle.Colors[ImGuiCol_FrameBgActive]  = Utils::SrgbToLinear(ImVec4 { 0.204f, 0.227f, 0.247f, 1.0f }); // BG50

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

		// TODO : Add Color Palette and link RGB In Panel and Viewport Background color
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
