#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Platform/Vulkan/VulkanUtils.h"

#include "Atlas/src/Core/Application.h"

namespace Atlas
{
    VulkanContext::VulkanContext()
    {
        CreateInstance();

#ifndef NDEBUG
        SetupDebugMessenger();
#endif // !NDEBUG

        CreateSurface();

        PickPhysicalDevice();
        CreateLogicalDevice();

        CreateSwapChain();
        CreateImageViews();

        CreateTransferCommandPool();

        SelectDepthFormat();

        Reflect();
    }

    VulkanContext::~VulkanContext()
    {
    }

    void VulkanContext::CreateInstance()
    {
        Application& app = Application::Get();

        vk::ApplicationInfo appInfo
        {
            .pApplicationName   = app.GetWindow().GetTitle().c_str(),
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName        = "Atlas Engine",
            .engineVersion      = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion         = m_ApiVersion
        };

        /* --------- REQUIRED LAYERS -------- */
        std::vector<char const*> requiredLayers;

#ifndef NDEBUG
        requiredLayers.assign(m_ValidationLayers.begin(), m_ValidationLayers.end());
#endif // !NDEBUG

        auto layerProperties = m_Context.enumerateInstanceLayerProperties();

        auto unsupportedLayerIt =
            std::ranges::find_if(requiredLayers,
                [&layerProperties](auto const& requiredLayer)
                {
                    return std::ranges::none_of(layerProperties,
                        [requiredLayer](auto const& layerProperty)
                        {
                            return strcmp(layerProperty.layerName, requiredLayer) == 0;
                        }
                    );
                }
            );

        if (unsupportedLayerIt != requiredLayers.end())
        {
            throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
        }

        /* --------- REQUIRED EXTENSIONS -------- */
        auto requiredExtensions = app.GetWindow().GetRequiredInstanceExtensions();

#ifndef NDEBUG
        requiredExtensions.push_back(vk::EXTDebugUtilsExtensionName);
#endif // !NDEBUG

        auto extensionProperties = m_Context.enumerateInstanceExtensionProperties();
        auto unsupportedPropertyIt =
            std::ranges::find_if(requiredExtensions,
                [&extensionProperties](auto const& requiredExtension)
                {
                    return std::ranges::none_of(extensionProperties,
                        [requiredExtension](auto const& extensionProperty)
                        {
                            return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
                        }
                    );
                }
            );

        if (unsupportedPropertyIt != requiredExtensions.end())
        {
            throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
        }

        vk::InstanceCreateInfo createInfo
        {
            .pApplicationInfo        = &appInfo,
            .enabledLayerCount       = static_cast<uint32_t>(requiredLayers.size()),
            .ppEnabledLayerNames     = requiredLayers.data(),
            .enabledExtensionCount   = static_cast<uint32_t>(requiredExtensions.size()),
            .ppEnabledExtensionNames = requiredExtensions.data()
        };

        m_Instance = vk::raii::Instance(m_Context, createInfo);
    }

    void VulkanContext::CreateSurface()
    {
        VkSurfaceKHR _surface;
        Application& app = Application::Get();

        if (app.Get().GetWindow().CreateWindowSurface(*m_Instance, &_surface))
        {
            throw std::runtime_error("failed to create window surface!");
        }

        m_Surface = vk::raii::SurfaceKHR(m_Instance, _surface);
    }

    void VulkanContext::PickPhysicalDevice()
    {
        std::vector<vk::raii::PhysicalDevice> physicalDevices = m_Instance.enumeratePhysicalDevices();

        auto const devIter = std::ranges::find_if(physicalDevices, [&](auto const& physicalDevice)
            {
                return IsDeviceSuitable(physicalDevice);
            }
        );

        if (devIter == physicalDevices.end())
        {
            throw std::runtime_error("failed to find a suitable GPU!");
        }

        m_PhysicalDevice = *devIter;
    }

    void VulkanContext::CreateLogicalDevice()
    {
        std::vector<vk::QueueFamilyProperties> queueFamilyProperties = m_PhysicalDevice.getQueueFamilyProperties();

        for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
        {
            if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
                m_PhysicalDevice.getSurfaceSupportKHR(qfpIndex, *m_Surface))
            {
                m_QueueIndex = qfpIndex;
                break;
            }
        }
        if (m_QueueIndex == ~0)
        {
            throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
        }

        vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan12Features, vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT> featureChain = {
            { // vk::PhysicalDeviceFeatures2
                .features = {
                    .independentBlend                       = vk::True,
                    .samplerAnisotropy                      = vk::True,
                    .shaderSampledImageArrayDynamicIndexing = vk::True
                }
            },
            { // vk::PhysicalDeviceVulkan12Features
                .descriptorBindingSampledImageUpdateAfterBind = vk::True,
                .descriptorBindingPartiallyBound              = vk::True,
                .runtimeDescriptorArray                       = vk::True
            },
            { // vk::PhysicalDeviceVulkan13Features
                .synchronization2 = vk::True,
                .dynamicRendering = vk::True
            },
            { // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
                .extendedDynamicState = vk::True
            }
        };

        float queuePriority = 0.5f;

        vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
            .queueFamilyIndex = m_QueueIndex,
            .queueCount       = 1,
            .pQueuePriorities = &queuePriority
        };

        vk::DeviceCreateInfo deviceCreateInfo{
            .pNext                   = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount    = 1,
            .pQueueCreateInfos       = &deviceQueueCreateInfo,
            .enabledExtensionCount   = static_cast<uint32_t>(m_RequiredDeviceExtension.size()),
            .ppEnabledExtensionNames = m_RequiredDeviceExtension.data()
        };

        m_Device = vk::raii::Device(m_PhysicalDevice, deviceCreateInfo);
        m_Queue  = vk::raii::Queue (m_Device, m_QueueIndex, 0);
    }

    void VulkanContext::CreateSwapChain()
    {
        vk::SurfaceCapabilitiesKHR        surfaceCapabilities   = m_PhysicalDevice.getSurfaceCapabilitiesKHR(*m_Surface);
        std::vector<vk::SurfaceFormatKHR> availableFormats      = m_PhysicalDevice.getSurfaceFormatsKHR     (*m_Surface);
        std::vector<vk::PresentModeKHR>   availablePresentModes = m_PhysicalDevice.getSurfacePresentModesKHR(*m_Surface);

        m_SwapChainExtent              = ChooseSwapExtent       (surfaceCapabilities  );
        uint32_t minImageCount         = ChooseSwapMinImageCount(surfaceCapabilities  );
        m_SwapChainSurfaceFormat       = ChooseSwapSurfaceFormat(availableFormats     );
        vk::PresentModeKHR presentMode = ChooseSwapPresentMode  (availablePresentModes);

        vk::SwapchainCreateInfoKHR swapChainCreateInfo{
            .surface          = *m_Surface,
            .minImageCount    = minImageCount,
            .imageFormat      = m_SwapChainSurfaceFormat.format,
            .imageColorSpace  = m_SwapChainSurfaceFormat.colorSpace,
            .imageExtent      = m_SwapChainExtent,
            .imageArrayLayers = 1,
            .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled,
            .imageSharingMode = vk::SharingMode::eExclusive,
            .preTransform     = surfaceCapabilities.currentTransform,
            .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
            .presentMode      = presentMode,
            .clipped          = true
        };

        m_SwapChain       = vk::raii::SwapchainKHR(m_Device, swapChainCreateInfo);
        m_SwapChainImages = m_SwapChain.getImages();
    }

    void VulkanContext::CreateImageViews()
    {
        assert(m_SwapChainImageViews.empty());

        vk::ImageViewCreateInfo imageViewCreateInfo{
            .viewType         = vk::ImageViewType::e2D,
            .format           = m_SwapChainSurfaceFormat.format,
            .subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}
        };

        for (auto& image : m_SwapChainImages)
        {
            imageViewCreateInfo.image = image;
            m_SwapChainImageViews.emplace_back(m_Device, imageViewCreateInfo);
        }
    }

    void VulkanContext::CreateTransferCommandPool()
    {
        vk::CommandPoolCreateInfo transferPoolInfo{
            .flags            = vk::CommandPoolCreateFlagBits::eTransient,
            .queueFamilyIndex = m_QueueIndex
        };
        m_TransferCommandPool = vk::raii::CommandPool(m_Device, transferPoolInfo);
    }

    void VulkanContext::SelectDepthFormat()
    {
        m_DepthFormat = VulkanUtils::FindSupportedFormat(
            m_PhysicalDevice,
            { vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint },
            vk::ImageTiling::eOptimal,
            vk::FormatFeatureFlagBits::eDepthStencilAttachment);
    }

    void VulkanContext::CleanupSwapChain()
    {
        m_SwapChainImageViews.clear();
        m_SwapChain = nullptr;
    }

    void VulkanContext::RecreateSwapChain()
    {
        m_Device.waitIdle();

        CleanupSwapChain();

        CreateSwapChain();
        CreateImageViews();
    }

    bool VulkanContext::IsDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice) const
    {
        bool supportsVulkan = physicalDevice.getProperties().apiVersion >= m_ApiVersion;

        auto queueFamilies    = physicalDevice.getQueueFamilyProperties();
        bool supportsGraphicsAndPresent = false;
        for (uint32_t queueIndex = 0; queueIndex < queueFamilies.size(); ++queueIndex)
        {
            const auto& queueFamily = queueFamilies[queueIndex];
            if ((queueFamily.queueFlags & vk::QueueFlagBits::eGraphics) &&
                physicalDevice.getSurfaceSupportKHR(queueIndex, *m_Surface))
            {
                supportsGraphicsAndPresent = true;
                break;
            }
        }

        auto availableDeviceExtensions     = physicalDevice.enumerateDeviceExtensionProperties();
        bool supportsAllRequiredExtensions =
            std::ranges::all_of(m_RequiredDeviceExtension,
                [&availableDeviceExtensions](auto const& requiredDeviceExtension)
                {
                    return std::ranges::any_of(availableDeviceExtensions,
                        [requiredDeviceExtension](auto const& availableDeviceExtension)
                        {
                            return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0;
                        }
                    );
                }
            );

        auto features = physicalDevice.template getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceVulkan12Features,
            vk::PhysicalDeviceVulkan13Features,
            vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

        bool supportsRequiredFeatures =
            features.template get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy                          &&
            features.template get<vk::PhysicalDeviceFeatures2>().features.shaderSampledImageArrayDynamicIndexing     &&
            features.template get<vk::PhysicalDeviceVulkan12Features>().descriptorBindingSampledImageUpdateAfterBind &&
            features.template get<vk::PhysicalDeviceVulkan12Features>().descriptorBindingPartiallyBound              &&
            features.template get<vk::PhysicalDeviceVulkan12Features>().runtimeDescriptorArray                       &&
            features.template get<vk::PhysicalDeviceVulkan13Features>().synchronization2                             &&
            features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering                             &&
            features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;

        return supportsVulkan && supportsGraphicsAndPresent && supportsAllRequiredExtensions && supportsRequiredFeatures;
    }

    uint32_t VulkanContext::ChooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& surfaceCapabilities)
    {
        auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);

        if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount))
        {
            minImageCount = surfaceCapabilities.maxImageCount;
        }

        return minImageCount;
    }

    vk::SurfaceFormatKHR VulkanContext::ChooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats)
    {
        assert(!availableFormats.empty());

        const auto formatIt = std::ranges::find_if(availableFormats, [](const auto& format)
            {
                return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
            }
        );

        return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
    }

    vk::PresentModeKHR VulkanContext::ChooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes)
    {
        assert(std::ranges::any_of(availablePresentModes, [](auto presentMode)
            {
                return presentMode == vk::PresentModeKHR::eFifo;
            }
        ));

        return std::ranges::any_of(availablePresentModes, [](const vk::PresentModeKHR value)
            {
                return vk::PresentModeKHR::eMailbox == value;
            }
        ) ? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
    }

    vk::Extent2D VulkanContext::ChooseSwapExtent(vk::SurfaceCapabilitiesKHR const& capabilities)
    {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        {
            return capabilities.currentExtent;
        }

        Application& app = Application::Get();

        std::pair<int, int> framebufferSize = app.GetWindow().GetFramebufferSize();

        return {
            std::clamp<uint32_t>(framebufferSize.first,  capabilities.minImageExtent.width,  capabilities.maxImageExtent.width ),
            std::clamp<uint32_t>(framebufferSize.second, capabilities.minImageExtent.height, capabilities.maxImageExtent.height) };
    }

    void VulkanContext::Reflect()
    {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(*m_PhysicalDevice, &deviceProperties);

        ATLAS_CORE_INFO("Vulkan Info:");
        ATLAS_CORE_INFO("  Physical Device:");
        ATLAS_CORE_INFO("    Name: {0}", deviceProperties.deviceName);
        ATLAS_CORE_INFO("    ID: {0}", deviceProperties.deviceID);
        ATLAS_CORE_INFO("    Driver version: {0}", deviceProperties.driverVersion);
        ATLAS_CORE_INFO("    API version: {0}", deviceProperties.apiVersion);
    }

#ifndef NDEBUG
    static VKAPI_ATTR vk::Bool32 VKAPI_CALL DebugCallback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT       severity,
        vk::DebugUtilsMessageTypeFlagsEXT              type,
        const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void*                                         pUserData)
    {
        std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;

        return vk::False;
    }

    void VulkanContext::SetupDebugMessenger()
    {
        constexpr vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
        );

        constexpr vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
            vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
        );

        constexpr vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
            .messageSeverity = severityFlags,
            .messageType     = messageTypeFlags,
            .pfnUserCallback = &DebugCallback
        };

        m_DebugMessenger = m_Instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
    }
#endif // !NDEBUG
}