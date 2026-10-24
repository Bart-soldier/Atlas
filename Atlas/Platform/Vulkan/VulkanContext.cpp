#include "Atlas/Platform/Vulkan/VulkanContext.h"

#include "Atlas/Core/Application.h"

#include <iostream>

namespace Atlas
{
	void VulkanContext::Init()
	{
        CreateInstance();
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
}