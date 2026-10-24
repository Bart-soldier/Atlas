#include "Atlas/Platform/Vulkan/VulkanContext.h"

#include "Atlas/Core/Application.h"

#include <iostream>

namespace Atlas
{
    VulkanContext::VulkanContext()
    {
        Init();
    }

	void VulkanContext::Init()
	{
        CreateInstance();

#ifndef NDEBUG
        SetupDebugMessenger();
#endif // !NDEBUG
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
            .apiVersion         = vk::ApiVersion14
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