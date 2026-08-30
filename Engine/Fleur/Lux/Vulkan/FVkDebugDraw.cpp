#include "FVkDebugDraw.h"

#include <array>
#include <utility>

FVkDebugDraw::~FVkDebugDraw()
{

    m_LineBuffers.clear();
    m_LineBuffers.shrink_to_fit();

    m_PointBuffers.clear();
    m_PointBuffers.shrink_to_fit();
}

void FVkDebugDraw::Create(const FVkDevice* device, const FVkSwapchain* swapchain, vk::FVkShader* primitivesShader, vk::FVkShader* geometryShader,
                          VkDescriptorSet geometryTexturesDescriptorSet, VkSampleCountFlagBits sampleCount,
                          VkFormat depthFormat, uint32_t framesInFlight)
{
    m_Device = device->GetLogicalDevice();
    m_DescriptorCapabilities = device->GetDescriptorCapabilities();
    m_PhysicalDevice = device->GetPhysicalDevice();
    m_PrimitivesShader = primitivesShader;
    m_GeometryShader = geometryShader;
    m_GeometryTexturesDescriptorSet = geometryTexturesDescriptorSet;
    m_ColorFormat = swapchain->GetImageFormat();
    m_Extent = swapchain->GetSwapchainExtent();
    m_SampleCount = sampleCount;
    m_DepthFormat = depthFormat;
    m_FramesInFlight = framesInFlight;

    // TODO: allocate per-frame vertex buffers (line + point), capacity kVertexBufferSize.
    //   m_LineBuffers.resize(framesInFlight);
    //   for (auto& b : m_LineBuffers) { b = new FVkBuffer(); b->Init(m_Device, m_PhysicalDevice,
    //       VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, kVertexBufferSize, sizeof(SDebugVertex)); }
    //   m_PointBuffers likewise.

    uint32_t frameCount = swapchain->GetSwapchainImageCount();
    m_LineBuffers.reserve(frameCount);
    m_PointBuffers.reserve(frameCount);
    m_GeometryBuffers.reserve(frameCount);
    for (size_t i = 0; i < frameCount; i++)
    {
        FVkBuffer& lineBuffer = m_LineBuffers.emplace_back();
        lineBuffer.Init(m_Device, m_PhysicalDevice, device->GetMemoryTracker(), FVkAllocationCategory::Buffer,
                        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, kVertexBufferSize, kVertexBufferStride);

        FVkBuffer& pointBuffer = m_PointBuffers.emplace_back();
        pointBuffer.Init(m_Device, m_PhysicalDevice, device->GetMemoryTracker(), FVkAllocationCategory::Buffer,
                         VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, kVertexBufferSize, kVertexBufferStride);

        FVkBuffer& geometryBuffer = m_GeometryBuffers.emplace_back();
        geometryBuffer.Init(m_Device, m_PhysicalDevice, device->GetMemoryTracker(), FVkAllocationCategory::Buffer,
                            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, sizeof(GeometryVertex) * kMaxVertsPerFrame,
                            sizeof(GeometryVertex));
    }

    createPipelines();

    m_Initialized = true;
}

void FVkDebugDraw::createPipelines()
{
    if (m_PrimitivesShader)
    {
        if (!m_PrimitivesShader->isInitialized())
        {
            assert(false);
        }

        vk::GetPipelineInfo linePipelineInfo{};
        linePipelineInfo.cullMode = VK_CULL_MODE_BACK_BIT;
        linePipelineInfo.depthCompareOp = VK_COMPARE_OP_LESS;
        linePipelineInfo.depthTestEnable = true;
        linePipelineInfo.depthWriteEnable = true;
        linePipelineInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        linePipelineInfo.samplesCount = m_SampleCount;
        linePipelineInfo.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        linePipelineInfo.colorFormat = m_ColorFormat;
        linePipelineInfo.depthFormat = m_DepthFormat;

        m_PrimitivesPipelineLayout = std::make_shared<FVkPipelineLayout>();
        m_PrimitivesPipelineLayout->Init(m_Device, *m_PrimitivesShader, m_DescriptorCapabilities);
        m_LinePipeline = &m_PipelineCache.Get(*m_PrimitivesShader, linePipelineInfo, m_PrimitivesPipelineLayout);
        assert(m_LinePipeline);

        vk::GetPipelineInfo pointPipelineInfo{};
        pointPipelineInfo.cullMode = VK_CULL_MODE_BACK_BIT;
        pointPipelineInfo.depthCompareOp = VK_COMPARE_OP_LESS;
        pointPipelineInfo.depthTestEnable = true;
        pointPipelineInfo.depthWriteEnable = true;
        pointPipelineInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        pointPipelineInfo.samplesCount = m_SampleCount;
        pointPipelineInfo.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
        pointPipelineInfo.colorFormat = m_ColorFormat;
        pointPipelineInfo.depthFormat = m_DepthFormat;

        m_PointPipeline = &m_PipelineCache.Get(*m_PrimitivesShader, pointPipelineInfo, m_PrimitivesPipelineLayout);
        assert(m_PointPipeline);
    }

    if (m_GeometryShader)
    {
        if (!m_GeometryShader->isInitialized())
        {
            assert(false);
        }

        vk::GetPipelineInfo quadPipelineInfo{};
        quadPipelineInfo.blendEnable = true;
        quadPipelineInfo.cullMode = VK_CULL_MODE_NONE;
        quadPipelineInfo.depthCompareOp = VK_COMPARE_OP_LESS;
        quadPipelineInfo.depthTestEnable = true;
        quadPipelineInfo.depthWriteEnable = true;
        quadPipelineInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        quadPipelineInfo.samplesCount = m_SampleCount;
        quadPipelineInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        quadPipelineInfo.colorFormat = m_ColorFormat;
        quadPipelineInfo.depthFormat = m_DepthFormat;

        m_GeometryPipelineLayout = std::make_shared<FVkPipelineLayout>();
        m_GeometryPipelineLayout->Init(m_Device, *m_GeometryShader, m_DescriptorCapabilities);
        m_QuadPipeline = &m_PipelineCache.Get(*m_GeometryShader, quadPipelineInfo, m_GeometryPipelineLayout);
        assert(m_QuadPipeline);
    }

}

static uint32_t to8(float v)
{
    v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    return static_cast<uint32_t>(v * 255.0f);
}
static uint32_t packColor(Fleur::Vec3 c)
{
    return to8(c.r) | (to8(c.g) << 8) | (to8(c.b) << 16) | 0xFF000000u;
}

void FVkDebugDraw::AddLine(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 color)
{
    m_Lines.push_back({a, Fleur::Vec4(color, 1.f)});
    m_Lines.push_back({b, Fleur::Vec4(color, 1.f)});
}

void FVkDebugDraw::AddPoint(Fleur::Vec3 p, Fleur::Vec3 color, float size)
{
    // TODO: point size — needs a push-constant or per-vertex size field (SDebugVertex has none yet).
    m_Points.push_back({p, Fleur::Vec4(color, 1.f)});
}

void FVkDebugDraw::AddQuad(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 c, Fleur::Vec3 d, Fleur::Vec4 color)
{
    m_Quads.push_back({a, Fleur::Vec2(0, 0)});
    m_Quads.push_back({b, Fleur::Vec2(1, 0)});
    m_Quads.push_back({c, Fleur::Vec2(1, 1)});
    m_Quads.push_back({c, Fleur::Vec2(1, 1)});
    m_Quads.push_back({d, Fleur::Vec2(0, 1)});
    m_Quads.push_back({a, Fleur::Vec2(0, 0)});
    m_GeometryMaterials.push_back({-1, 0, color});
    m_GeometryDrawInfos.push_back({6, static_cast<uint32_t>(m_Quads.size() - 6), static_cast<uint32_t>(m_GeometryMaterials.size() - 1)});
}

void FVkDebugDraw::AddQuad(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 c, Fleur::Vec3 d, uint32_t textureIdx)
{
    m_Quads.push_back({a, Fleur::Vec2(0, 0)});
    m_Quads.push_back({b, Fleur::Vec2(1, 0)});
    m_Quads.push_back({c, Fleur::Vec2(1, 1)});
    m_Quads.push_back({c, Fleur::Vec2(1, 1)});
    m_Quads.push_back({d, Fleur::Vec2(0, 1)});
    m_Quads.push_back({a, Fleur::Vec2(0, 0)});
    m_GeometryMaterials.push_back({static_cast<int32_t>(textureIdx), 1});
    m_GeometryDrawInfos.push_back({6, static_cast<uint32_t>(m_Quads.size() - 6), static_cast<uint32_t>(m_GeometryMaterials.size() - 1)});
}

void FVkDebugDraw::AddBillboard(Fleur::Vec3 center, Fleur::Vec2 size, uint32_t textureIdx)
{
    m_Billboards.push_back({center, size, textureIdx});
}

void FVkDebugDraw::Frustum(const Fleur::Mat4& invViewProj, Fleur::Vec3 color)
{
    const std::array<Fleur::Vec4, 8> clipCorners = {
        Fleur::Vec4(-1.f, -1.f, 0.f, 1.f), Fleur::Vec4(1.f, -1.f, 0.f, 1.f), Fleur::Vec4(1.f, 1.f, 0.f, 1.f), Fleur::Vec4(-1.f, 1.f, 0.f, 1.f),
        Fleur::Vec4(-1.f, -1.f, 1.f, 1.f), Fleur::Vec4(1.f, -1.f, 1.f, 1.f), Fleur::Vec4(1.f, 1.f, 1.f, 1.f), Fleur::Vec4(-1.f, 1.f, 1.f, 1.f),
    };

    std::array<Fleur::Vec3, 8> worldCorners{};
    for (size_t i = 0; i < clipCorners.size(); ++i)
    {
        const Fleur::Vec4 world = invViewProj * clipCorners[i];
        worldCorners[i] = Fleur::Vec3(world) / world.w;
    }

    static constexpr std::array<std::pair<uint32_t, uint32_t>, 12> edges = {
        std::make_pair(0u, 1u), std::make_pair(1u, 2u), std::make_pair(2u, 3u), std::make_pair(3u, 0u), std::make_pair(4u, 5u),
        std::make_pair(5u, 6u), std::make_pair(6u, 7u), std::make_pair(7u, 4u), std::make_pair(0u, 4u), std::make_pair(1u, 5u),
        std::make_pair(2u, 6u), std::make_pair(3u, 7u),
    };

    for (const auto& [a, b] : edges)
        AddLine(worldCorners[a], worldCorners[b], color);
}

void FVkDebugDraw::RecordWorld(FVkCommandBuffer& cmd, const Fleur::Graphics::SFLCameraData& cameraData, uint32_t frameIndex)
{
    Fleur::Mat4 viewProj = cameraData.proj * cameraData.view;

    if (!m_Lines.empty())
    {
        m_LineBuffers[frameIndex].MemCopy(m_Lines.data(), m_Lines.size() * sizeof(SDebugVertex));
        cmd.BindPipeline(m_LinePipeline->GetPipeline());
        cmd.BindVertexBuffer(&m_LineBuffers[frameIndex].GetBuffer());
        cmd.PushConstant(m_LinePipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, viewProj);
        cmd.Draw(static_cast<uint32_t>(m_Lines.size()), 0);
    }

    if (!m_Points.empty())
    {
        m_PointBuffers[frameIndex].MemCopy(m_Points.data(), m_Points.size() * sizeof(SDebugVertex));
        cmd.BindPipeline(m_PointPipeline->GetPipeline());
        cmd.BindVertexBuffer(&m_PointBuffers[frameIndex].GetBuffer());
        cmd.PushConstant(m_PointPipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, viewProj);
        cmd.Draw(static_cast<uint32_t>(m_Points.size()), 0);
    }
    if (!m_Quads.empty() || !m_Billboards.empty())
    {
        std::vector<GeometryVertex> geometry = m_Quads;
        std::vector<PrimitiveGeometryDrawInfo> drawInfos = m_GeometryDrawInfos;

        if (!m_Billboards.empty())
        {
            Fleur::Mat4 invView = Fleur::Math::inverse(cameraData.view);
            Fleur::Vec3 right = Fleur::Math::normalize(Fleur::Vec3(invView[0]));
            Fleur::Vec3 up = Fleur::Math::normalize(Fleur::Vec3(invView[1]));

            for (const auto& billboard : m_Billboards)
            {
                Fleur::Vec3 halfRight = right * (billboard.size.x * 0.5f);
                Fleur::Vec3 halfUp = up * (billboard.size.y * 0.5f);

                Fleur::Vec3 a = billboard.center - halfRight + halfUp;
                Fleur::Vec3 b = billboard.center + halfRight + halfUp;
                Fleur::Vec3 c = billboard.center + halfRight - halfUp;
                Fleur::Vec3 d = billboard.center - halfRight - halfUp;

                uint32_t vertexOffset = static_cast<uint32_t>(geometry.size());
                geometry.push_back({a, Fleur::Vec2(0, 0)});
                geometry.push_back({b, Fleur::Vec2(1, 0)});
                geometry.push_back({c, Fleur::Vec2(1, 1)});
                geometry.push_back({c, Fleur::Vec2(1, 1)});
                geometry.push_back({d, Fleur::Vec2(0, 1)});
                geometry.push_back({a, Fleur::Vec2(0, 0)});

                m_GeometryMaterials.push_back({static_cast<int32_t>(billboard.textureIdx), 1});
                drawInfos.push_back({6, vertexOffset, static_cast<uint32_t>(m_GeometryMaterials.size() - 1)});
            }
        }

        m_GeometryBuffers[frameIndex].MemCopy(geometry.data(), geometry.size() * sizeof(GeometryVertex));
        cmd.BindPipeline(m_QuadPipeline->GetPipeline());
        cmd.BindVertexBuffer(&m_GeometryBuffers[frameIndex].GetBuffer());
        cmd.BindDescriptorSets(m_QuadPipeline->GetPipelineLayout(), &m_GeometryTexturesDescriptorSet, 1);
        for (const auto& drawInfo : drawInfos)
        {
            const auto& material = m_GeometryMaterials[drawInfo.materialIdx];
            DebugGeometryPushConstant pushConstant{};
            pushConstant.viewProj = viewProj;
            pushConstant.params.x = material.textureIdx;
            pushConstant.params.y = material.textureSource;
            pushConstant.color = material.color;
            cmd.PushConstant(m_QuadPipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, pushConstant);
            cmd.Draw(drawInfo.vertexCount, drawInfo.vertexOffset);
        }
    }

}
void FVkDebugDraw::Clear()
{
    m_Lines.clear();
    m_Points.clear();
    m_Quads.clear();
    m_Billboards.clear();
    m_GeometryMaterials.clear();
    m_GeometryDrawInfos.clear();
}
