#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

// The Vulkan instance, the debug messenger attached to it, and the window surface.
//
// All three are created once at startup and destroyed once at shutdown, in the reverse
// order; keeping them together is what makes that order visible in one place instead of
// four numbered steps in the renderer's destructor.
class FVkInstance
{
public:
    FVkInstance() = default;
    ~FVkInstance();

    FVkInstance(const FVkInstance&) = delete;
    FVkInstance& operator=(const FVkInstance&) = delete;

    // Creates the instance with the given extensions, attaches the debug messenger when
    // validation is on, and makes the surface for this window.
    void Create(bool enableValidation, const std::vector<const char*>& instanceExtensions, const std::vector<const char*>& validationLayers,
                void* nativeWindowHandle);

    // The surface must outlive the swapchain built on it, so the renderer calls this at the
    // point in its teardown where that already holds rather than leaving it to the
    // destructor.
    void Destroy();

    VkInstance Get() const
    {
        return m_Instance;
    }

    VkSurfaceKHR GetSurface() const
    {
        return m_Surface;
    }

    bool ValidationEnabled() const
    {
        return m_ValidationsEnabled;
    }

private:
    void createInstance(const std::vector<const char*>& instanceExtensions, const std::vector<const char*>& validationLayers);
    void setupDebugMessenger();
    void createSurface(void* nativeWindowHandle);

    struct Version
    {
        int Major{0};
        int Minor{0};
        int Patch{0};
    };

    Version m_Version;
    VkInstance m_Instance{VK_NULL_HANDLE};
    VkDebugUtilsMessengerEXT m_DebugMessenger{VK_NULL_HANDLE};
    VkSurfaceKHR m_Surface{VK_NULL_HANDLE};
    bool m_ValidationsEnabled{false};
};
