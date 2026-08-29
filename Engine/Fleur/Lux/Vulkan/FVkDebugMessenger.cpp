#include "FVkDebugMessenger.h"

#include <Fleur/Log.h>

#include <sstream>
#include <string>

namespace vk
{
PFN_vkCmdBeginDebugUtilsLabelEXT myVkCmdBeginDebugUtilsLabelEXT = nullptr;
PFN_vkCmdEndDebugUtilsLabelEXT myVkCmdEndDebugUtilsLabelEXT = nullptr;
PFN_vkSetDebugUtilsObjectNameEXT SetDebugUtilsObjectNameEXT = nullptr;

namespace
{
const char* SeverityToString(VkDebugUtilsMessageSeverityFlagBitsEXT severity)
{
    switch (severity)
    {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
        return "VERBOSE";
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        return "INFO";
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        return "WARNING";
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        return "ERROR";
    default:
        return "UNKNOWN";
    }
}

std::string MessageTypeToString(VkDebugUtilsMessageTypeFlagsEXT type)
{
    std::string result;

    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT)
        result += "GENERAL ";

    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
        result += "VALIDATION ";

    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
        result += "PERFORMANCE ";

    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT)
        result += "DEVICE_ADDRESS_BINDING ";

    return result.empty() ? "UNKNOWN" : result;
}

const char* ObjectTypeToString(VkObjectType type)
{
    switch (type)
    {
    case VK_OBJECT_TYPE_INSTANCE:
        return "INSTANCE";
    case VK_OBJECT_TYPE_PHYSICAL_DEVICE:
        return "PHYSICAL_DEVICE";
    case VK_OBJECT_TYPE_DEVICE:
        return "DEVICE";
    case VK_OBJECT_TYPE_QUEUE:
        return "QUEUE";
    case VK_OBJECT_TYPE_SEMAPHORE:
        return "SEMAPHORE";
    case VK_OBJECT_TYPE_COMMAND_BUFFER:
        return "COMMAND_BUFFER";
    case VK_OBJECT_TYPE_FENCE:
        return "FENCE";
    case VK_OBJECT_TYPE_DEVICE_MEMORY:
        return "DEVICE_MEMORY";
    case VK_OBJECT_TYPE_BUFFER:
        return "BUFFER";
    case VK_OBJECT_TYPE_IMAGE:
        return "IMAGE";
    case VK_OBJECT_TYPE_EVENT:
        return "EVENT";
    case VK_OBJECT_TYPE_QUERY_POOL:
        return "QUERY_POOL";
    case VK_OBJECT_TYPE_BUFFER_VIEW:
        return "BUFFER_VIEW";
    case VK_OBJECT_TYPE_IMAGE_VIEW:
        return "IMAGE_VIEW";
    case VK_OBJECT_TYPE_SHADER_MODULE:
        return "SHADER_MODULE";
    case VK_OBJECT_TYPE_PIPELINE_CACHE:
        return "PIPELINE_CACHE";
    case VK_OBJECT_TYPE_PIPELINE_LAYOUT:
        return "PIPELINE_LAYOUT";
    case VK_OBJECT_TYPE_RENDER_PASS:
        return "RENDER_PASS";
    case VK_OBJECT_TYPE_PIPELINE:
        return "PIPELINE";
    case VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT:
        return "DESCRIPTOR_SET_LAYOUT";
    case VK_OBJECT_TYPE_SAMPLER:
        return "SAMPLER";
    case VK_OBJECT_TYPE_DESCRIPTOR_POOL:
        return "DESCRIPTOR_POOL";
    case VK_OBJECT_TYPE_DESCRIPTOR_SET:
        return "DESCRIPTOR_SET";
    case VK_OBJECT_TYPE_FRAMEBUFFER:
        return "FRAMEBUFFER";
    case VK_OBJECT_TYPE_COMMAND_POOL:
        return "COMMAND_POOL";
    case VK_OBJECT_TYPE_SWAPCHAIN_KHR:
        return "SWAPCHAIN_KHR";
    default:
        return "UNKNOWN";
    }
}

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType,
                                             const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData)
{
    (void)pUserData;

    if (messageSeverity < VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        return VK_FALSE;

    std::ostringstream oss;

    oss << "\n[Vulkan][" << SeverityToString(messageSeverity) << "] "
        << "[" << MessageTypeToString(messageType) << "]\n";

    if (pCallbackData->pMessageIdName)
        oss << "MessageIdName: " << pCallbackData->pMessageIdName << "\n";

    oss << "MessageIdNumber: " << pCallbackData->messageIdNumber << "\n";

    if (pCallbackData->pMessage)
        oss << "Message: " << pCallbackData->pMessage << "\n";

    if (pCallbackData->objectCount > 0)
    {
        oss << "Objects:\n";

        for (uint32_t i = 0; i < pCallbackData->objectCount; ++i)
        {
            const auto& object = pCallbackData->pObjects[i];

            oss << "  [" << i << "] "
                << "type=" << ObjectTypeToString(object.objectType) << ", handle=0x" << std::hex << object.objectHandle << std::dec;

            if (object.pObjectName)
                oss << ", name=" << object.pObjectName;
            else
                oss << ", name=<unnamed>";

            oss << "\n";
        }
    }

    if (pCallbackData->queueLabelCount > 0)
    {
        oss << "Queue labels:\n";

        for (uint32_t i = 0; i < pCallbackData->queueLabelCount; ++i)
        {
            oss << "  [" << i << "] " << pCallbackData->pQueueLabels[i].pLabelName << "\n";
        }
    }

    if (pCallbackData->cmdBufLabelCount > 0)
    {
        oss << "Command buffer labels:\n";

        for (uint32_t i = 0; i < pCallbackData->cmdBufLabelCount; ++i)
        {
            oss << "  [" << i << "] " << pCallbackData->pCmdBufLabels[i].pLabelName << "\n";
        }
    }

    FL_CORE_INFO("[Vulkan] {}", oss.str());

    return VK_FALSE;
}
}  // namespace

void LoadDebugUtilsInstanceFunctions(VkInstance instance)
{
    myVkCmdBeginDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(vkGetInstanceProcAddr(instance, "vkCmdBeginDebugUtilsLabelEXT"));
    myVkCmdEndDebugUtilsLabelEXT = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(vkGetInstanceProcAddr(instance, "vkCmdEndDebugUtilsLabelEXT"));
}

void LoadDebugUtilsDeviceFunctions(VkDevice device)
{
    SetDebugUtilsObjectNameEXT = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(device, "vkSetDebugUtilsObjectNameEXT"));
}

void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
{
    createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = debugCallback;
}

VkResult CreateDebugUtilsMessenger(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator,
                                   VkDebugUtilsMessengerEXT* pDebugMessenger)
{
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func == nullptr)
        return VK_ERROR_EXTENSION_NOT_PRESENT;

    return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
}

void DestroyDebugUtilsMessenger(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator)
{
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr)
    {
        func(instance, debugMessenger, pAllocator);
    }
}

}  // namespace vk
