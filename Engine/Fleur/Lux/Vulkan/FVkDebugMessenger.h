#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>
#include <type_traits>

namespace vk
{
// Fetched once from the instance/device. Passes bracket their command ranges with the
// label pair, which is what makes RenderDoc group draws by pass name.
extern PFN_vkCmdBeginDebugUtilsLabelEXT myVkCmdBeginDebugUtilsLabelEXT;
extern PFN_vkCmdEndDebugUtilsLabelEXT myVkCmdEndDebugUtilsLabelEXT;
extern PFN_vkSetDebugUtilsObjectNameEXT SetDebugUtilsObjectNameEXT;

// VK_EXT_debug_utils entry points are not exported statically, so each one has to come
// through vkGetInstanceProcAddr / vkGetDeviceProcAddr. The pointers stay null when the
// extension is absent; the call sites check before using them.
void LoadDebugUtilsInstanceFunctions(VkInstance instance);
void LoadDebugUtilsDeviceFunctions(VkDevice device);

// Severity/type filter plus the callback that formats messages into the engine log.
void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);

VkResult CreateDebugUtilsMessenger(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator,
                                   VkDebugUtilsMessengerEXT* pDebugMessenger);
void DestroyDebugUtilsMessenger(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator);

// Names an object immediately; no command buffer is involved.
template <typename VulkanHandle>
VkResult SetObjectName(PFN_vkSetDebugUtilsObjectNameEXT func, VkDevice device, VkObjectType objectType, VulkanHandle handle, const char* name)
{
    if (func == nullptr || name == nullptr || handle == VulkanHandle{})
        return VK_SUCCESS;

    uint64_t handleValue = 0;

    if constexpr (std::is_pointer_v<VulkanHandle>)
    {
        handleValue = reinterpret_cast<uint64_t>(handle);
    }
    else
    {
        handleValue = static_cast<uint64_t>(handle);
    }

    VkDebugUtilsObjectNameInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType = objectType;
    info.objectHandle = handleValue;
    info.pObjectName = name;
    return func(device, &info);
}


}  // namespace vk
