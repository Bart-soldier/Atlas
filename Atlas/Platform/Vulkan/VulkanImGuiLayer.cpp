#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanImGuiLayer.h"

#include "Atlas/Core/Application.h"
#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/Renderer/Renderer.h"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>
#include <GLFW/glfw3.h>

namespace Atlas
{
	VulkanImGuiLayer::VulkanImGuiLayer()
	{
		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		ImGui::StyleColorsDark();

		ImGuiStyle& style = ImGui::GetStyle();
		style.WindowRounding = 0.0f;
		style.FrameRounding = 2.0f;
		style.Colors[ImGuiCol_WindowBg] = ImVec4{ 0.165f, 0.188f, 0.208f, 1.0f };
		style.Colors[ImGuiCol_DockingEmptyBg] = ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f };
		style.Colors[ImGuiCol_PopupBg] = ImVec4{ 0.130f, 0.153f, 0.173f, 1.0f };
		style.Colors[ImGuiCol_Text] = ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f };
		style.Colors[ImGuiCol_TextDisabled] = ImVec4{ 0.522f, 0.600f, 0.679f, 1.0f };
		style.Colors[ImGuiCol_Border] = ImVec4{ 0.416f, 0.440f, 0.459f, 1.0f };
		style.Colors[ImGuiCol_MenuBarBg] = ImVec4{ 0.130f, 0.153f, 0.173f, 1.0f };
		style.Colors[ImGuiCol_TitleBg] = ImVec4{ 0.274f, 0.298f, 0.318f, 1.0f };
		style.Colors[ImGuiCol_TitleBgActive] = ImVec4{ 0.274f, 0.298f, 0.318f, 1.0f };
		style.Colors[ImGuiCol_Tab] = ImVec4{ 0.274f, 0.298f, 0.318f, 1.0f };
		style.Colors[ImGuiCol_TabHovered] = ImVec4{ 0.165f, 0.188f, 0.208f, 1.0f };
		style.Colors[ImGuiCol_TabSelected] = ImVec4{ 0.204f, 0.227f, 0.247f, 1.0f };
		style.Colors[ImGuiCol_FrameBg] = ImVec4{ 0.204f, 0.227f, 0.247f, 1.0f };
		style.Colors[ImGuiCol_FrameBgHovered] = ImVec4{ 0.130f, 0.153f, 0.173f, 1.0f };
		style.Colors[ImGuiCol_Button] = ImVec4{ 0.130f, 0.153f, 0.173f, 1.0f };
		style.Colors[ImGuiCol_ButtonHovered] = ImVec4{ 0.090f, 0.114f, 0.133f, 1.0f };
		style.Colors[ImGuiCol_Header] = ImVec4{ 0.130f, 0.153f, 0.173f, 1.0f };
		style.Colors[ImGuiCol_HeaderHovered] = ImVec4{ 0.090f, 0.114f, 0.133f, 1.0f };

		ImGui_ImplGlfw_InitForVulkan(
			static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow()),
			true);

		const std::array<vk::DescriptorPoolSize, 11> poolSizes = {
			vk::DescriptorPoolSize{ vk::DescriptorType::eSampler,                1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eCombinedImageSampler,  1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eSampledImage,          1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageImage,          1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformTexelBuffer,    1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageTexelBuffer,    1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformBuffer,          1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageBuffer,          1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformBufferDynamic,   1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageBufferDynamic,   1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eInputAttachment,        1000 }
		};
		vk::DescriptorPoolCreateInfo poolInfo {
			.flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
			.maxSets       = 1000 * static_cast<uint32_t>(poolSizes.size()),
			.poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
			.pPoolSizes    = poolSizes.data()
		};
		m_DescriptorPool = vk::raii::DescriptorPool(device, poolInfo);

		const uint32_t imageCount = static_cast<uint32_t>(context.GetSwapChainImages().size());
		const VkFormat colorFormat = static_cast<VkFormat>(context.GetSwapChainSurfaceFormat().format);

		ImGui_ImplVulkan_InitInfo initInfo{};
		initInfo.ApiVersion = VK_API_VERSION_1_3;
		initInfo.Instance = *context.GetInstance();
		initInfo.PhysicalDevice = *context.GetPhysicalDevice();
		initInfo.Device = *device;
		initInfo.QueueFamily = context.GetQueueIndex();
		initInfo.Queue = *context.GetQueue();
		initInfo.DescriptorPool = static_cast<VkDescriptorPool>(*m_DescriptorPool);
		initInfo.MinImageCount = imageCount;
		initInfo.ImageCount = imageCount;
		initInfo.UseDynamicRendering = true;
		initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorFormat;

		if (!ImGui_ImplVulkan_Init(&initInfo))
		{
			throw std::runtime_error("Failed to initialize ImGui Vulkan backend");
		}

		RegisterViewportTexture(Renderer::GetViewportImageView());
	}

	void VulkanImGuiLayer::RegisterViewportTexture(void* imageView)
	{
		RemoveViewportTexture();
		m_RegisteredImageView = imageView;
		if (imageView == nullptr)
			return;

		m_ViewportTexture = ImGui_ImplVulkan_AddTexture(
			reinterpret_cast<VkImageView>(imageView),
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		Renderer::SetViewportTexture(reinterpret_cast<void*>(m_ViewportTexture));
	}

	void VulkanImGuiLayer::RemoveViewportTexture()
	{
		if (m_ViewportTexture != VK_NULL_HANDLE)
		{
			ImGui_ImplVulkan_RemoveTexture(m_ViewportTexture);
			m_ViewportTexture = VK_NULL_HANDLE;
			Renderer::SetViewportTexture(nullptr);
		}
	}

	VulkanImGuiLayer::~VulkanImGuiLayer()
	{
		if (ImGui::GetCurrentContext() != nullptr)
		{
			Renderer::WaitIdle();
			ImGui_ImplVulkan_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();
		}
	}

	void VulkanImGuiLayer::Begin()
	{
		void* imageView = Renderer::GetViewportImageView();
		if (imageView != m_RegisteredImageView)
			RegisterViewportTexture(imageView);

		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
	}

	void VulkanImGuiLayer::End()
	{
		ImGui::Render();

		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), rendererAPI.GetCurrentCommandBuffer());
	}
}
