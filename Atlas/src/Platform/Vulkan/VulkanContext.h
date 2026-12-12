#pragma once

#include "Atlas/src/Renderer/GraphicsContext.h"
#include "Atlas/src/Core/Window.h"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace Atlas
{
	class VulkanContext : public GraphicsContext
	{
	public:
		VulkanContext();
		virtual ~VulkanContext();

		const uint32_t& GetAPIVersion() const { return m_ApiVersion; }

		const vk::raii::Device&                 GetDevice()                 const { return m_Device;                 }
		const vk::raii::Instance&               GetInstance()               const { return m_Instance;               }
		const vk::raii::PhysicalDevice&         GetPhysicalDevice()         const { return m_PhysicalDevice;         }
		const vk::raii::Queue&                  GetQueue()                  const { return m_Queue;                  }
		const uint32_t&                         GetQueueIndex()             const { return m_QueueIndex;             }
		const vk::raii::SwapchainKHR&           GetSwapChain()              const { return m_SwapChain;              }
		const std::vector<vk::Image>&           GetSwapChainImages()        const { return m_SwapChainImages;        }
		const vk::SurfaceFormatKHR&             GetSwapChainSurfaceFormat() const { return m_SwapChainSurfaceFormat; }
		const vk::Extent2D&                     GetSwapChainExtent()        const { return m_SwapChainExtent;        }
		const std::vector<vk::raii::ImageView>& GetSwapChainImageViews()    const { return m_SwapChainImageViews;    }
		const vk::raii::CommandPool&            GetTransferCommandPool()    const { return m_TransferCommandPool;    }
		const vk::Format&                       GetDepthFormat()            const { return m_DepthFormat;            }

		void RecreateSwapChain();

	private:
		void CreateInstance();
		void CreateSurface();
		void PickPhysicalDevice();
		void CreateLogicalDevice();
		void CreateSwapChain();
		void CreateImageViews();
		void CreateTransferCommandPool();

		void SelectDepthFormat();

		void CleanupSwapChain();

		bool IsDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice) const;

		static uint32_t             ChooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR        const& surfaceCapabilities  );
		static vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats     );
		static vk::PresentModeKHR   ChooseSwapPresentMode  (std::vector<vk::PresentModeKHR>   const& availablePresentModes);
		       vk::Extent2D         ChooseSwapExtent       (vk::SurfaceCapabilitiesKHR        const& capabilities         );

		void Reflect();

		const uint32_t m_ApiVersion = vk::ApiVersion13;

		vk::raii::Context        m_Context;
		vk::raii::Instance       m_Instance       = nullptr;
		vk::raii::SurfaceKHR     m_Surface        = nullptr;
		vk::raii::PhysicalDevice m_PhysicalDevice = nullptr;
		vk::raii::Device         m_Device         = nullptr;
		uint32_t                 m_QueueIndex     = ~0;
		vk::raii::Queue          m_Queue          = nullptr;

		vk::raii::SwapchainKHR           m_SwapChain = nullptr;
		std::vector<vk::Image>           m_SwapChainImages;
		vk::SurfaceFormatKHR             m_SwapChainSurfaceFormat;
		vk::Extent2D                     m_SwapChainExtent;
		std::vector<vk::raii::ImageView> m_SwapChainImageViews;

		vk::Format m_DepthFormat;

		vk::raii::CommandPool m_TransferCommandPool = nullptr;

		const std::vector<const char*> m_RequiredDeviceExtension =
		{
			vk::KHRSwapchainExtensionName
		};

#ifndef NDEBUG
		void SetupDebugMessenger();

		vk::raii::DebugUtilsMessengerEXT m_DebugMessenger   = nullptr;
		const std::vector<char const*>   m_ValidationLayers =
		{
			"VK_LAYER_KHRONOS_validation"
		};
#endif // !NDEBUG
	};
}