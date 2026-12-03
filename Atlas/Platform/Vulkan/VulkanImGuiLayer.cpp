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
	}

	void VulkanImGuiLayer::OnAttach()
	{
		ImGuiLayer::OnAttach();

		const VulkanContext& context = static_cast<const VulkanContext&>(Renderer::GetGraphicsContext());
		const vk::raii::Device& device = context.GetDevice();

		ImGui_ImplGlfw_InitForVulkan(
			static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow()),
			true
		);

		const std::array<vk::DescriptorPoolSize, 11> poolSizes = {
			vk::DescriptorPoolSize{ vk::DescriptorType::eSampler,              1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eCombinedImageSampler, 1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eSampledImage,         1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageImage,         1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformTexelBuffer,   1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageTexelBuffer,   1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformBuffer,        1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageBuffer,        1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eUniformBufferDynamic, 1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eStorageBufferDynamic, 1000 },
			vk::DescriptorPoolSize{ vk::DescriptorType::eInputAttachment,      1000 }
		};

		vk::DescriptorPoolCreateInfo poolInfo{
			.flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
			.maxSets       = 1000 * static_cast<uint32_t>(poolSizes.size()),
			.poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
			.pPoolSizes    = poolSizes.data()
		};

		m_DescriptorPool = vk::raii::DescriptorPool(device, poolInfo);

		const uint32_t imageCount  = static_cast<uint32_t>(context.GetSwapChainImages().size());
		const VkFormat colorFormat = static_cast<VkFormat>(context.GetSwapChainSurfaceFormat().format);

		ImGui_ImplVulkan_InitInfo initInfo{};
		initInfo.ApiVersion          = VK_API_VERSION_1_3;
		initInfo.Instance            = *context.GetInstance();
		initInfo.PhysicalDevice      = *context.GetPhysicalDevice();
		initInfo.Device              = *device;
		initInfo.QueueFamily         =  context.GetQueueIndex();
		initInfo.Queue               = *context.GetQueue();
		initInfo.DescriptorPool      = *m_DescriptorPool;
		initInfo.MinImageCount       = imageCount;
		initInfo.ImageCount          = imageCount;
		initInfo.UseDynamicRendering = true;
		initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount    = 1;
		initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorFormat;

		if (!ImGui_ImplVulkan_Init(&initInfo))
		{
			throw std::runtime_error("Failed to initialize ImGui Vulkan backend");
		}

		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		RegisterViewportTexture(
			Renderer::GetViewportImageView(),
			reinterpret_cast<void*>(rendererAPI.GetEditorViewportSampler()));
	}

	void VulkanImGuiLayer::RegisterViewportTexture(void* imageView, void* sampler)
	{
		RemoveViewportTexture();
		m_RegisteredImageView = imageView;
		m_RegisteredSampler = sampler;
		if (imageView == nullptr)
		{
			return;
		}

		m_ViewportTexture = ImGui_ImplVulkan_AddTexture(
			reinterpret_cast<VkSampler>(sampler),
			reinterpret_cast<VkImageView>(imageView),
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);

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
		m_RegisteredSampler = nullptr;
	}

	void VulkanImGuiLayer::OnDetach()
	{
		ImGuiLayer::OnDetach();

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
		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		void* imageView = Renderer::GetViewportImageView();
		void* sampler = reinterpret_cast<void*>(rendererAPI.GetEditorViewportSampler());

		if (imageView != m_RegisteredImageView || sampler != m_RegisteredSampler)
		{
			RegisterViewportTexture(imageView, sampler);
		}

		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		//ImGuizmo::BeginFrame();
	}

	void VulkanImGuiLayer::End()
	{
		ImGui::Render();
		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		if (!rendererAPI.IsEditorFrameActive())
			return;

		ImDrawData* drawData = ImGui::GetDrawData();

		ImGui_ImplVulkan_RenderDrawData(drawData, rendererAPI.GetCurrentCommandBuffer());

		ImGuiIO& io = ImGui::GetIO();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			GLFWwindow* backup_current_context = glfwGetCurrentContext();
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
			glfwMakeContextCurrent(backup_current_context);
		}

		Renderer::SubmitEditorFrame(drawData != nullptr && drawData->CmdListsCount > 0);
	}
}
