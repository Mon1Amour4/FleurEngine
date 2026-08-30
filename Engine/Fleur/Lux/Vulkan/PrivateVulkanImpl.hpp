#pragma once

#pragma region Includes& Definitions

#include <Fleur/Log.h>
#include <vulkan/vulkan.h>

#include <Fleur/Math/Math.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "DescriptorPoolAllocator.h"
#include "DirectionalShadowMath.hpp"
#include "FVkBuffer.h"
#include "FVkCommand.h"
#include "FVkDebugDraw.h"
#include "FVkDebugMessenger.h"
#include "FVkDrawList.h"
#include "FVkDynamicRendering.h"
#include "FVkGBuffer.h"
#include "FVkDevice.h"
#include "FVkFloor.h"
#include "FVkMultisampler.h"
#include "FVkOverlayPass.h"
#include "FVkPipeline.h"
#include "FVkPipelineCache.h"
#include "FVkPipelineLayout.h"
#include "FVkShader.h"
#include "FVkSkybox.h"
#include "FVkSwapchain.h"
#include "FVkTexture.h"
#include "PointLightShadowMap.h"
#include "Renderer_Vulkan.h"
#include "ShadowMapOffsetTexture.h"
#include "VkHelper.h"

#if defined(FL_CONF_DEBUG)
#define DBG_PRINT(moduleText, text)           \
    do                                        \
    {                                         \
        std::ostringstream logMessage;        \
        logMessage << moduleText << text;     \
        FL_CORE_INFO("{}", logMessage.str()); \
    } while (false);
#define DBG_PRINTM(text)                      \
    do                                        \
    {                                         \
        std::ostringstream logMessage;        \
        logMessage << "[Vulkan] " << text;    \
        FL_CORE_INFO("{}", logMessage.str()); \
    } while (false);
#else
#define DBG_PRINT(moduleText, text) \
    do                              \
    {                               \
    } while (false)
#define DBG_PRINTM(text) \
    do                   \
    {                    \
    } while (false)
#endif

constexpr uint32_t kVulkanApiVersion = VK_API_VERSION_1_4;
// Image2D.h has its own CUBEMAP_LAYERS_COUNT macro; this one is deliberately named
// differently so the two never collide in a translation unit that sees both.
constexpr uint32_t kCubemapLayersCount = FL_CUBEMAP_FACES;

constexpr uint32_t MAX_TEXTURES = FL_MAX_TEXTURES;
constexpr uint32_t POINT_LIGHTS_CAPACITY = FL_MAX_POINT_LIGHTS;

#pragma endregion

namespace vk
{
struct backend::impl
{
    impl(bool enableValidation, void* pNativeHandle, Fleur::SRect& framebufferSize, Fleur::Graphics::SFLImageView& fallback, uint32_t maxPointLights,
         uint32_t cascadeCount, Fleur::Graphics::LightSampling directionalLight, Fleur::Graphics::LightSampling pointLight,
         std::shared_ptr<spdlog::logger> logger);
    ~impl();

    std::shared_ptr<spdlog::logger> m_Logger;

    // TEMP_DEBUG_F4_NORMAL_MAP: remove with the F4 toggle.
    bool m_NormalMappingEnabled{true};

    bool beginFrame(const Fleur::Graphics::RenderFrameData& frameData);
    void endFrame();

    // MeshInstance
    struct
    {
        int Major;
        int Minor;
        int Patch;
    } m_InstanceVersion;
    VkInstance m_VulkanInstance;
    bool m_ValidationsEnabled{false};
    VkInstance createInstance(bool enableValidation, const std::vector<const char*>& instanceExtensions, const std::vector<const char*>& validationLayers);

    VkDebugUtilsMessengerEXT debugMessenger;
    void setupDebugMessenger();

    std::unique_ptr<FVkDevice> m_Device;
    std::unique_ptr<FVkSwapchain> m_Swapchain;
    VkSurfaceKHR m_Surface;
    VkSurfaceKHR createSurface(VkInstance instance, void* nativeHandle);
    std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME};

    // ---------- opaque pipelines ----------
    // Every FVkPipeline* below is non-owning: the pipelines live in FVkPipelineCache and
    // are handed out by pointer, so nothing here destroys them.

    FVkPipeline* m_OpaquePipeline{nullptr};
    FVkPipeline* createOpaquePipeline(Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pFragmentInfo,
                                      VkSampleCountFlagBits samplesCount);
    FVkPipeline* m_TransparentPipeline{nullptr};
    FVkPipeline* createTransparentPipeline(Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pFragmentInfo,
                                           VkSampleCountFlagBits samplesCount);

    FVkPipeline* m_ShadowPipeline{nullptr};
    FVkPipeline* createShadowPipeline(Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pGeometryInfo,
                                      Fleur::Graphics::SFLShaderBytecode pFragmentInfo, VkSampleCountFlagBits samplesCount);
    FVkPipeline* createGBufferPipeline(Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pFragmentInfo);
    FVkPipeline* createDeferredLightingPipeline(Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pFragmentInfo);
    FVkPipeline* createGraphicsPipeline(const char* shaderKey, Fleur::Graphics::SFLShaderBytecode pVertexInfo, Fleur::Graphics::SFLShaderBytecode pFragmentInfo,
                                        const vk::GetPipelineInfo& pipelineInfo, Fleur::Graphics::SFLShaderBytecode pGeometryInfo = {});

    struct FrameSceneResources
    {
        VkDescriptorSet m_ShadowMapDescriptorSet{VK_NULL_HANDLE};
        VkDescriptorSet m_DirectionalShadowMatricesDescriptor{VK_NULL_HANDLE};
        FVkBuffer m_DirectionalShadowMatricesBuffer;

        FVkBuffer m_SceneDataBuffer;
        VkDescriptorSet m_SceneDataDescriptor{VK_NULL_HANDLE};

        FVkBuffer m_SceneNodeTransformsStorageBuffer;
        VkDescriptorSet m_SceneNodeTransformsDescriptor{VK_NULL_HANDLE};

        VkDescriptorSet m_positionDescriptor{VK_NULL_HANDLE};
        VkDescriptorSet m_NormalDescriptor{VK_NULL_HANDLE};
        VkDescriptorSet m_albedoDescriptor{VK_NULL_HANDLE};
    };

    PointLightShadowMap m_PointLightShadowMaps;
    VkDescriptorSet m_PointLightsDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorSet m_PointLightShadowMapsDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorSet m_ShadowMapOffsetDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorSet m_OverlayShadowMapDescriptorSet{VK_NULL_HANDLE};

    std::shared_ptr<FVkPipelineLayout> m_OpaquePipelineLayout;
    std::shared_ptr<FVkPipelineLayout> m_ShadowPipelineLayout;
    std::shared_ptr<FVkPipelineLayout> m_GBufferPipelineLayout;
    std::shared_ptr<FVkPipelineLayout> m_DeferredLightingPipelineLayout;
    bool m_OpaqueDescriptorSetsInitialized{false};
    vk::abstraction::DescriptorAllocator m_GBufferMaterialDescriptors;
    bool m_GBufferMaterialDescriptorsInitialized{false};
    FVkPipelineCache m_PipelineCache;
    std::unordered_map<std::string, std::shared_ptr<FVkPipelineLayout>> m_PipelineLayouts;
    struct Frame
    {
        FVkCommandPool m_CommandPools;
        FVkCommandBuffer m_CommandBuffers;
        VkFence m_InFlightFences{VK_NULL_HANDLE};
        VkSemaphore m_ImagesAvailable{VK_NULL_HANDLE};

        FVkTexture m_DirectionalLightShadowMap;

        // Persistent frame descriptors: scene UBO/SSBO and shadow maps.
        vk::abstraction::DescriptorAllocator frameDescriptors;
        FrameSceneResources scene;
    };

    Frame& GetCurrentFrame()
    {
        return m_Frames[m_CurrentFrame];
    }
    std::vector<Frame> m_Frames;
    std::vector<VkSemaphore> m_RenderFinished;
    std::unique_ptr<FVkCommandPool> m_ImmediateCommandPool;

    std::unique_ptr<FVkBuffer> m_VertexBuffer;
    std::unique_ptr<FVkBuffer> m_IndexBuffer;

    std::vector<Fleur::Mat4> m_InstanceNodeTransforms;

    std::unique_ptr<FVkBuffer> m_PointLightsBuffer;
    // VkDescriptorSet m_PointLightDescriptorSet;
    uint32_t m_MaxPointLights{0};

    std::vector<InstancesBatch> m_Batches;
    std::vector<PrimitiveDrawInfo> m_Primitives;
    std::vector<InstanceDrawInfo> m_Instances;

    std::vector<FLFrameDrawItem> m_OpaqueDrawItems;
    std::vector<FLFrameDrawItem> m_TransparentDrawItems;

    std::unordered_map<AssetID, uint32_t> m_RegisteredModels;

    void registerModel(AssetID id, const SVertexData* vertices, uint32_t verticesCount, const uint32_t* indices, uint32_t indexCount,
                       const Fleur::Mat4* transformNodes, uint32_t transformNodesCount, const FLPrimitiveDrawItem* primitives, uint32_t primitiveCount,
                       const FLInstanceItem* srcInstances, uint32_t instanceCount);
    void unregisterModel(AssetID id);
    void drawModel(AssetID id, const Fleur::Mat4& transform);
    VkDescriptorSet GetGBufferMaterialDescriptorSet(PrimitiveDrawInfo& primitive, VkDescriptorSetLayout materialSetLayout,
                                                     VkImageView fallbackImageView);
    void ClearFrameDrawItems();

    uint32_t m_CurrentFrame{0};
    static constexpr uint32_t kFramesInFlight = 3;
    uint32_t m_FramesInFlight{kFramesInFlight};
    uint32_t m_ImageIndex = 0;
    std::vector<VkImageLayout> m_SwapchainImageLayouts;

    void uploadTextures(Fleur::Graphics::SFLImageViewInfo* pInfo);

    VkSampler createTextureSampler();
    VkSampler createShadowMapSampler();
    void createRenderFinishedSemaphores();
    void destroyRenderFinishedSemaphores();

    VkSampler m_ImageSampler;
    std::unordered_map<AssetID, FVkTexture> m_TextureMap;

    void updateTextureDescriptorSet(VkDescriptorSet& set, uint32_t idx, VkImageView imageView, VkSampler& sampler);

    uint32_t m_FallbackTextureIdx;
    std::unique_ptr<FVkTexture> m_FallbackCubemapTexture;
    void createFallbackTexture(Fleur::Graphics::SFLImageView& pInfo);

    std::unique_ptr<FVkMultisampler> m_MultisampledRenderTarget;

    FVkUploadContext uploadContext()
    {
        return FVkUploadContext{{m_Device->GetLogicalDevice(), m_Device->GetPhysicalDevice(), &m_Device->GetMemoryTracker()},
                                m_ImmediateCommandPool->GetCommandPool(), m_Device->GetGraphicsQueue()};
    }

    void createTexture(Fleur::Graphics::SFLImageView& view, FVkTexture& texture, VkFormat format, VkImageAspectFlags aspect, uint32_t mipLevels,
                       uint32_t layerCount);

    FVkTexture m_DepthRenderTarget;
    VkSampler m_ShadowMapSampler{VK_NULL_HANDLE};
    void updateShadowMapDescriptorSets();
    ShadowMapOffsetTexture m_ShadowMapOffsetTexture;

    struct ShadowMapFrustumSettings
    {
        Fleur::Vec3 center{0.0f, 0.0f, 0.0f};
        float halfSize{50.0f};
        float nearDistanceFactor{0.3f};
        float farExtension{100.0f};
    };
    ShadowMapFrustumSettings m_ShadowMapFrustumSettings;

    void startResize();
    void endResize(Fleur::SRect& rect);

    bool m_WindowResizeIsInProgress{false};

    void BeginShadowRendering();
    void ExecuteShadowPass();
    void UpdateDirectionalShadowFrustum(const Fleur::Vec3& lightDirection);
    void ExecuteDirectionalShadowSubpass();
    void ExecutePointLightShadowSubpass();
    void ExecuteMainPass();
    void SubmitFrame();

    struct DirectionalLightShadowFrustum
    {
        Fleur::Mat4 lightSpaceMatrix{};

        Fleur::Vec3 center{0.0f};
        float radius{0.0f};
    };

    DirectionalLightShadowFrustum BuildDirectionalShadowFrustum(const std::array<Fleur::Vec4, 8>& corners, const Fleur::Vec3& lightDirection,
                                                                const std::array<Fleur::Vec4, 8>* casterCorners = nullptr,
                                                                size_t cascadeIndex = std::numeric_limits<size_t>::max()) const;
    static constexpr size_t kMaxCascadeCount = FL_MAX_CASCADE_COUNT;

    struct DirectionalShadowMatrices
    {
        std::array<Fleur::Mat4, kMaxCascadeCount> lightSpaceMatrices{};
        uint32_t cascadeCount = 0;
        uint32_t padding[3]{};
        std::array<Fleur::Vec4, 4> cascadeSplits{};
    };

    static_assert(sizeof(DirectionalShadowMatrices) == 1104);
    static_assert(offsetof(DirectionalShadowMatrices, lightSpaceMatrices) == 0);
    static_assert(offsetof(DirectionalShadowMatrices, cascadeCount) == 1024);
    static_assert(offsetof(DirectionalShadowMatrices, cascadeSplits) == 1040);

    std::array<DirectionalLightShadowFrustum, kMaxCascadeCount> m_CascadeShadowFrustums{};
    mutable std::array<float, kMaxCascadeCount> m_StableCascadeHalfWidths{};
    mutable std::array<float, kMaxCascadeCount> m_StableCascadeHalfHeights{};

    // ---------- textures ----------
    VkDescriptorSet m_TextureDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorPool m_DescriptorPool{VK_NULL_HANDLE};

    void initializeOpaqueDescriptorSets();

    void createTextureDescriptorPool();

    void createTextureDescriptorSets();


    // ---------- skybox ----------
    std::unique_ptr<FVkSkybox> m_Skybox;
    std::unique_ptr<FVkFloor> m_Floor;
    const Fleur::Graphics::ShaderRegistry* m_ShaderRegistry{nullptr};
    Fleur::Graphics::BoundingBox m_ShadowSceneBounds{};
    bool m_HasShadowSceneBounds{false};
    Fleur::Vec3 m_LastDirectionalLightDirection{0.0f};
    bool m_HasLastDirectionalLightDirection{false};
    uint32_t m_CascadeCount{5};
    Fleur::Graphics::LightSampling m_DirectionalLightSampling{Fleur::Graphics::LightSampling::Default};
    Fleur::Graphics::LightSampling m_PointLightSampling{Fleur::Graphics::LightSampling::Default};
    void setShaderRegistry(const Fleur::Graphics::ShaderRegistry& shaders)
    {
        m_ShaderRegistry = &shaders;
    }
    void setShadowSceneBounds(const Fleur::Graphics::BoundingBox& bounds)
    {
        m_ShadowSceneBounds = bounds;
        m_HasShadowSceneBounds = true;
        m_StableCascadeHalfWidths.fill(0.0f);
        m_StableCascadeHalfHeights.fill(0.0f);
    }
    void setShadowSettings(uint32_t cascadeCount, Fleur::Graphics::LightSampling directionalLight, Fleur::Graphics::LightSampling pointLight)
    {
        m_CascadeCount = std::clamp(cascadeCount, 1u, static_cast<uint32_t>(kMaxCascadeCount));
        m_DirectionalLightSampling = directionalLight;
        m_PointLightSampling = pointLight;
    }
    Fleur::Graphics::SFLShaderBytecode shaderInfo(std::string_view name) const;
    void createSkybox(AssetID id, SFLShaderStages shaderStages);
    void setSkybox(AssetID id);
    void createFloor(AssetID texture, SFLShaderStages shaderStages, float height);
    void setFloor(AssetID texture, float height);

    std::unordered_map<std::string, vk::FVkShader> m_ShaderMap;

    void createPass(EFLPassKind kind, SFLShaderStages shaderStages);
    void updateGBufferLightingDescriptorSet();

    // Builds a depth attachment from scratch: picks a supported depth format, creates the
    // image and its view, and leaves it in DEPTH_STENCIL_ATTACHMENT_OPTIMAL ready to be
    // rendered into. Also used to rebuild one, since Create destroys what was there.
    void createDepthAttachment(FVkTexture& texture, VkExtent2D extent, VkSampleCountFlagBits samples, bool sampled, uint32_t layerCount);
    void createShadowPass(EFLShadowPassKind kind, SFLShaderStages shaderStages);


    // Debug
    std::unique_ptr<FVkDebugDraw> m_DebugDraw;
    std::unique_ptr<FVkOverlayPass> m_OverlayPass;

    std::vector<SFLPointLight> m_PointLights;
    void updatePointLight(const SFLPointLight* light, uint32_t lightCount);

    // Descriptors
    Fleur::Graphics::RenderFrameData m_FrameData;

    bool m_FloorTextureWasLoaded{false};
    int32_t m_FloorTextureIdx{-1};

    Fleur::ShadowMath::CascadeSplits<kMaxCascadeCount> m_CascadeSplits;

    FVkPipeline* m_GBufferPipeline{nullptr};
    FVkPipeline* m_DeferredLightingPipeline{nullptr};
    VkDescriptorSet m_GBufferLightingDescriptorSet{VK_NULL_HANDLE};
    std::unique_ptr<FVkGBuffer> m_GBuffer;
    void ExecuteGBufferPass();
    void ExecuteLightingPass();
};


}  // namespace vk
