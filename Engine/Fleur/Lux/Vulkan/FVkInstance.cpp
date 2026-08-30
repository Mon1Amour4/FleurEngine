// vkCreateWin32SurfaceKHR only exists if the platform is selected before vulkan.h is seen,
// so this block has to precede the header below.
#if defined(FLEUR_PLATFORM_WIN)
#define NOMINMAX
#define NOGDI
#include <windows.h>
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#include "FVkInstance.h"

#include <Fleur/Log.h>

#include <algorithm>
#include <cassert>
#include <list>
#include <string>

#include "FVkDebugMessenger.h"
#include "VkHelper.h"

namespace
{
constexpr uint32_t kVulkanApiVersion = VK_API_VERSION_1_4;
}

FVkInstance::~FVkInstance()
{
    Destroy();
}

void FVkInstance::Create(bool enableValidation, const std::vector<const char*>& instanceExtensions, const std::vector<const char*>& validationLayers,
                         void* nativeWindowHandle)
{
    m_ValidationsEnabled = enableValidation;

    createInstance(instanceExtensions, validationLayers);
    setupDebugMessenger();
    vk::LoadDebugUtilsInstanceFunctions(m_Instance);
    createSurface(nativeWindowHandle);
}

void FVkInstance::Destroy()
{
    if (m_Instance == VK_NULL_HANDLE)
        return;

    if (m_Surface != VK_NULL_HANDLE)
        vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);

    if (m_ValidationsEnabled && m_DebugMessenger != VK_NULL_HANDLE)
        vk::DestroyDebugUtilsMessenger(m_Instance, m_DebugMessenger, nullptr);

    vkDestroyInstance(m_Instance, nullptr);

    m_Surface = VK_NULL_HANDLE;
    m_DebugMessenger = VK_NULL_HANDLE;
    m_Instance = VK_NULL_HANDLE;
}

void FVkInstance::createInstance(const std::vector<const char*>& instanceExtensions, const std::vector<const char*>& validationLayers)
{
    uint32_t instanceVersion = 0;
    VK_CHECK(vkEnumerateInstanceVersion(&instanceVersion));
    m_Version.Major = VK_API_VERSION_MAJOR(instanceVersion);
    m_Version.Minor = VK_API_VERSION_MINOR(instanceVersion);
    m_Version.Patch = VK_API_VERSION_PATCH(instanceVersion);
#if defined(FL_CONF_DEBUG)
    FL_CORE_INFO("[Vulkan] Vulkan Version: Major: {}, Minor: {}, Patch: {}", m_Version.Major, m_Version.Minor, m_Version.Patch);
#endif

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Fleur Engine";
    appInfo.applicationVersion = kVulkanApiVersion;
    appInfo.pEngineName = "Fleur Engine";
    appInfo.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    appInfo.apiVersion = VK_MAKE_API_VERSION(0, m_Version.Major, m_Version.Minor, 0);

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};

    if (m_ValidationsEnabled)
    {
        uint32_t availableLayerCount = 0;
        vkEnumerateInstanceLayerProperties(&availableLayerCount, nullptr);

        std::vector<VkLayerProperties> availableLayers(availableLayerCount);
        vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers.data());
#if defined(FL_CONF_DEBUG)
        FL_CORE_INFO("[Vulkan] available validation layers:");
        for (const VkLayerProperties& layer : availableLayers)
        {
            FL_CORE_INFO("\t{}  spec_v: {} impl_v: {} {}", layer.layerName, layer.specVersion, layer.implementationVersion, layer.description);
        }
#endif
        // Every requested layer must be present; a missing one would silently disable
        // validation for the whole run.
        {
            std::list<std::string> layers(validationLayers.begin(), validationLayers.end());
            for (const auto& layer : availableLayers)
            {
                auto it = std::find(layers.begin(), layers.end(), layer.layerName);
                if (it != layers.end())
                {
                    layers.erase(it);
                }
            }
            assert(layers.empty());
        }

        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();

        vk::PopulateDebugMessengerCreateInfo(debugCreateInfo);
        createInfo.pNext = &debugCreateInfo;
    }
    else
    {
        createInfo.enabledLayerCount = 0;
    }

    uint32_t extensionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> props(extensionCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, props.data());

#if defined(FL_CONF_DEBUG)
    FL_CORE_INFO("[Vulkan] available extensions:");
    for (const VkExtensionProperties& ext : props)
    {
        FL_CORE_INFO("\t{} v:{}", ext.extensionName, ext.specVersion);
    }
#endif
    // Same reasoning as the layers above: a missing extension has to fail loudly here rather
    // than at the first call that needs it.
    {
        std::list<std::string> extensions(instanceExtensions.begin(), instanceExtensions.end());
        for (const auto& ext : props)
        {
            auto it = std::find(extensions.begin(), extensions.end(), ext.extensionName);
            if (it != extensions.end())
            {
                extensions.erase(it);
            }
        }
        assert(extensions.empty());
    }
    createInfo.enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size());
    createInfo.ppEnabledExtensionNames = instanceExtensions.data();

    VK_CHECK(vkCreateInstance(&createInfo, nullptr, &m_Instance));
}

void FVkInstance::setupDebugMessenger()
{
    if (!m_ValidationsEnabled)
        return;

    VkDebugUtilsMessengerCreateInfoEXT createInfo{};
    vk::PopulateDebugMessengerCreateInfo(createInfo);

    if (vk::CreateDebugUtilsMessenger(m_Instance, &createInfo, nullptr, &m_DebugMessenger) != VK_SUCCESS)
    {
        FL_CORE_ERROR("[Vulkan] Failed to set up debug messenger");
    }
}

void FVkInstance::createSurface(void* nativeWindowHandle)
{
#if defined(FLEUR_PLATFORM_WIN)
    VkWin32SurfaceCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    createInfo.hwnd = reinterpret_cast<HWND>(nativeWindowHandle);
    createInfo.hinstance = GetModuleHandle(nullptr);

    VK_CHECK(vkCreateWin32SurfaceKHR(m_Instance, &createInfo, nullptr, &m_Surface));
#endif
}
