#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanImGuiLayer.h"

#include "Atlas/src/Core/Application.h"
#include "Atlas/src/Renderer/Renderer.h"
#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/src/Platform/Vulkan/VulkanContext.h"

// TODO: REMOVE
#include "Atlas/src/Platform/Vulkan/VulkanFramebuffer.h"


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
		initInfo.ApiVersion          = context.GetAPIVersion();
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
			ATLAS_CORE_ERROR("Failed to initialize ImGui Vulkan backend.");
		}

		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const uint32_t framesInFlight = rendererAPI.GetFramesInFlight();

		m_ViewportTextures.assign(framesInFlight, VK_NULL_HANDLE);
		m_RegisteredImageViews.assign(framesInFlight, nullptr);

		SyncViewportTextures(framesInFlight);
	}

	void VulkanImGuiLayer::SyncViewportTextures(uint32_t framesInFlight)
	{
		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());

		auto framebuffer = static_cast<VulkanFramebuffer*>(Renderer::GetCurrentFramebuffer().get());

		const auto& views = framebuffer->GetFramebufferColorImageViews(); // Or expose a getter on VulkanRendererAPI

		if (views.size() != framesInFlight)
			return;

		bool anyChanged = false;
		for (uint32_t i = 0; i < framesInFlight; ++i)
		{
			void* currentView = reinterpret_cast<void*>(static_cast<VkImageView>(*views[i]));
			if (currentView != m_RegisteredImageViews[i])
			{
				anyChanged = true;
				break;
			}
		}

		if (!anyChanged)
			return;

		Renderer::WaitIdle();

		for (uint32_t i = 0; i < framesInFlight; ++i)
		{
			if (m_ViewportTextures[i] != VK_NULL_HANDLE)
			{
				ImGui_ImplVulkan_RemoveTexture(m_ViewportTextures[i]);
				m_ViewportTextures[i] = VK_NULL_HANDLE;
			}

			void* currentView = reinterpret_cast<void*>(static_cast<VkImageView>(*views[i]));
			m_RegisteredImageViews[i] = currentView;

			if (currentView != nullptr)
			{
				m_ViewportTextures[i] = ImGui_ImplVulkan_AddTexture(
					reinterpret_cast<VkImageView>(currentView),
					VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				);
			}
		}

		const uint32_t frameIndex = rendererAPI.GetFrameIndex();
		Renderer::SetFramebuffer(reinterpret_cast<void*>(m_ViewportTextures[frameIndex]));
	}

	void VulkanImGuiLayer::ClearViewportTextures()
	{
		Renderer::WaitIdle();
		for (auto& tex : m_ViewportTextures)
		{
			if (tex != VK_NULL_HANDLE)
			{
				ImGui_ImplVulkan_RemoveTexture(tex);
				tex = VK_NULL_HANDLE;
			}
		}
		std::fill(m_RegisteredImageViews.begin(), m_RegisteredImageViews.end(), nullptr);
		Renderer::SetFramebuffer(nullptr);
	}

	void VulkanImGuiLayer::OnDetach()
	{
		if (ImGui::GetCurrentContext() != nullptr)
		{
			ClearViewportTextures();
			ImGui_ImplVulkan_Shutdown();
			ImGui_ImplGlfw_Shutdown();
		}

		ImGuiLayer::OnDetach();
	}

	void VulkanImGuiLayer::Begin()
	{
		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		SyncViewportTextures(rendererAPI.GetFramesInFlight());

		const uint32_t frameIndex = rendererAPI.GetFrameIndex();
		Renderer::SetFramebuffer(reinterpret_cast<void*>(m_ViewportTextures[frameIndex]));

		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		//ImGuizmo::BeginFrame();
	}

	void VulkanImGuiLayer::End()
	{
		ImGui::Render();

		Renderer::BeginImGuiRenderingPass();

		const auto& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), rendererAPI.GetCurrentCommandBuffer());

		Renderer::EndImGuiRenderingPass();

		ImGuiIO& io = ImGui::GetIO();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			GLFWwindow* backup_current_context = glfwGetCurrentContext();
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
			glfwMakeContextCurrent(backup_current_context);
		}
	}
}
