#include "FVkPipeline.h"
#include "FVkPipelineLayout.h"

#include <cassert>

FVkPipeline::FVkPipeline()
    : m_Device(nullptr)
    , m_Pipeline(nullptr)
    , m_PipelineLayout(nullptr)
{
}

FVkPipeline::~FVkPipeline()
{
    Destroy();
}

void FVkPipeline::Destroy()
{
    if (m_Pipeline)
        vkDestroyPipeline(m_Device, m_Pipeline, nullptr);
    m_Pipeline = VK_NULL_HANDLE;
    m_PipelineLayout = VK_NULL_HANDLE;
    m_Device = VK_NULL_HANDLE;
}

void FVkPipeline::Init(VkDevice device, FGraphicsPipelineDesc& desc, const FVkPipelineLayout& pipelineLayout)
{
    const FGraphicsPipelineState& state = desc.state;

    assert(pipelineLayout.Get() != VK_NULL_HANDLE);
    assert(state.cullMode != VK_CULL_MODE_FLAG_BITS_MAX_ENUM);
    assert(state.frontFace != VK_FRONT_FACE_MAX_ENUM);
    assert(desc.shaderStages && desc.shaderStages->size() > 0);

    m_Device = device;
    m_PipelineLayout = pipelineLayout.Get();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = state.topology;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkRect2D scissor{.offset = VkOffset2D{0, 0}, .extent = VkExtent2D{1, 1}};

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = state.samplesCount;
    multisampling.minSampleShading = 1.0f;           // Optional
    multisampling.pSampleMask = nullptr;             // Optional
    multisampling.alphaToCoverageEnable = VK_FALSE;  // Optional
    multisampling.alphaToOneEnable = VK_FALSE;       // Optional

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = state.cullMode;
    rasterizer.frontFace = state.frontFace;
    rasterizer.depthBiasEnable = state.depthBiasEnable ? VK_TRUE : VK_FALSE;
    rasterizer.depthBiasConstantFactor = state.depthBiasConstantFactor;
    rasterizer.depthBiasClamp = state.depthBiasClamp;
    rasterizer.depthBiasSlopeFactor = state.depthBiasSlopeFactor;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = desc.colorBlendAttachment.blendEnable;
    colorBlendAttachment.colorWriteMask = desc.colorBlendAttachment.colorWriteMask;
    colorBlendAttachment.srcColorBlendFactor = desc.colorBlendAttachment.srcColorBlendFactor;
    colorBlendAttachment.dstColorBlendFactor = desc.colorBlendAttachment.dstColorBlendFactor;
    colorBlendAttachment.colorBlendOp = desc.colorBlendAttachment.colorBlendOp;
    colorBlendAttachment.srcAlphaBlendFactor = desc.colorBlendAttachment.srcAlphaBlendFactor;
    colorBlendAttachment.dstAlphaBlendFactor = desc.colorBlendAttachment.dstAlphaBlendFactor;
    colorBlendAttachment.alphaBlendOp = desc.colorBlendAttachment.alphaBlendOp;

    const uint32_t colorAttachmentCount = state.colorAttachmentCount;
    std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachments(colorAttachmentCount, colorBlendAttachment);

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.logicOp = VK_LOGIC_OP_COPY;  // Optional
    colorBlending.attachmentCount = colorAttachmentCount;
    colorBlending.pAttachments = colorBlendAttachments.empty() ? nullptr : colorBlendAttachments.data();
    colorBlending.blendConstants[0] = 0.0f;  // Optional
    colorBlending.blendConstants[1] = 0.0f;  // Optional
    colorBlending.blendConstants[2] = 0.0f;  // Optional
    colorBlending.blendConstants[3] = 0.0f;  // Optional

    std::vector<VkDynamicState> dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
    dynamicState.pDynamicStates = dynamicStates.data();

    VkPipelineDepthStencilStateCreateInfo depthStencil{.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                                                       .depthTestEnable = state.depthTestEnable,
                                                       .depthWriteEnable = state.depthWriteEnable,
                                                       .depthCompareOp = state.depthCompareOp,
                                                       .depthBoundsTestEnable = VK_FALSE,
                                                       .stencilTestEnable = VK_FALSE,
                                                       .front = {},
                                                       .back = {},
                                                       .minDepthBounds = 0.0f,
                                                       .maxDepthBounds = 1.0f};

    std::array<VkFormat, 8> fallbackFormats{};
    for (uint32_t i = 0; i < state.colorAttachmentCount && i < fallbackFormats.size(); ++i)
        fallbackFormats[i] = state.colorFormats[i] == VK_FORMAT_UNDEFINED && i == 0 ? state.colorFormat : state.colorFormats[i];

    VkPipelineRenderingCreateInfo renderingInfo{.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
                                                .pNext = nullptr,
                                                .colorAttachmentCount = state.colorAttachmentCount,
                                                .pColorAttachmentFormats = state.colorAttachmentCount > 0 ? fallbackFormats.data() : nullptr,
                                                .depthAttachmentFormat = state.depthFormat,
                                                .stencilAttachmentFormat = VK_FORMAT_UNDEFINED};

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext = &renderingInfo;
    pipelineInfo.stageCount = desc.shaderStages->size();
    pipelineInfo.pStages = desc.shaderStages->data();
    pipelineInfo.pVertexInputState = desc.pVertexInputState;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = nullptr;  // Optional
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.layout = m_PipelineLayout;
    pipelineInfo.renderPass = nullptr;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;  // Optional
    pipelineInfo.basePipelineIndex = -1;               // Optional

    VK_CHECK(vkCreateGraphicsPipelines(m_Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_Pipeline));
}
