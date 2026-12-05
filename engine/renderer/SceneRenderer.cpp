#include "SceneRenderer.h"
#include "engine/core/Log.h"

#include <stdexcept>
#include <fstream>
#include <vector>
#include <cstring>

namespace LAEEB {

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static std::vector<uint32_t> LoadSpirV(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
        throw std::runtime_error("SceneRenderer: cannot open shader: " + path);
    std::streamsize size = file.tellg();
    file.seekg(0);
    std::vector<uint32_t> code(static_cast<size_t>(size) / sizeof(uint32_t));
    file.read(reinterpret_cast<char*>(code.data()), size);
    return code;
}

static VkShaderModule CreateShaderModule(VkDevice device, const std::vector<uint32_t>& code) {
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = code.size() * sizeof(uint32_t);
    info.pCode    = code.data();
    VkShaderModule mod;
    if (vkCreateShaderModule(device, &info, nullptr, &mod) != VK_SUCCESS)
        throw std::runtime_error("SceneRenderer: shader module creation failed");
    return mod;
}

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
SceneRenderer::SceneRenderer(VkPhysicalDevice physDevice, VkDevice device,
                             VkRenderPass renderPass, const std::string& shaderDir)
    : m_PhysDevice(physDevice), m_Device(device), m_RenderPass(renderPass) {
    CreatePipeline(renderPass, shaderDir);
    LAEEB_LOG_INFO("SceneRenderer initialized.");
}

SceneRenderer::~SceneRenderer() {
    for (auto& [name, mesh] : m_Meshes)
        DestroyMesh(mesh);
    if (m_Pipeline != VK_NULL_HANDLE)
        vkDestroyPipeline(m_Device, m_Pipeline, nullptr);
    if (m_Layout != VK_NULL_HANDLE)
        vkDestroyPipelineLayout(m_Device, m_Layout, nullptr);
}

// ---------------------------------------------------------------------------
// Pipeline creation
// ---------------------------------------------------------------------------
void SceneRenderer::CreatePipeline(VkRenderPass renderPass, const std::string& shaderDir) {
    auto vertCode = LoadSpirV(shaderDir + "/scene_unlit.vert.spv");
    auto fragCode = LoadSpirV(shaderDir + "/scene_unlit.frag.spv");
    VkShaderModule vertMod = CreateShaderModule(m_Device, vertCode);
    VkShaderModule fragMod = CreateShaderModule(m_Device, fragCode);

    // Push constants: ViewProj(mat4) + Model(mat4) + Color(vec4) = 148 bytes
    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(MeshPushConstants);

    VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges    = &pushRange;
    if (vkCreatePipelineLayout(m_Device, &layoutInfo, nullptr, &m_Layout) != VK_SUCCESS)
        throw std::runtime_error("SceneRenderer: pipeline layout creation failed");

    // Vertex input: binding 0 — Vertex struct (pos, normal, uv)
    VkVertexInputBindingDescription binding{};
    binding.binding   = 0;
    binding.stride    = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[3]{};
    // location 0: position (vec3)
    attrs[0].location = 0; attrs[0].binding = 0;
    attrs[0].format   = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset   = offsetof(Vertex, Position);
    // location 1: normal (vec3)
    attrs[1].location = 1; attrs[1].binding = 0;
    attrs[1].format   = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset   = offsetof(Vertex, Normal);
    // location 2: UV (vec2)
    attrs[2].location = 2; attrs[2].binding = 0;
    attrs[2].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset   = offsetof(Vertex, UV);

    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount   = 1;
    vertexInput.pVertexBindingDescriptions      = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions    = attrs;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode    = VK_CULL_MODE_BACK_BIT;
    raster.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    // No depth attachment in the current render pass — depth test disabled
    depth.depthTestEnable  = VK_TRUE;
    depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState blendAtt{};
    blendAtt.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                              VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments    = &blendAtt;

    // Dynamic viewport/scissor
    VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynState{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynState.dynamicStateCount = 2;
    dynState.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1;
    viewport.scissorCount  = 1;

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertMod;
    stages[0].pName  = "main";
    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragMod;
    stages[1].pName  = "main";

    VkGraphicsPipelineCreateInfo pipeInfo{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipeInfo.stageCount          = 2;
    pipeInfo.pStages             = stages;
    pipeInfo.pVertexInputState   = &vertexInput;
    pipeInfo.pInputAssemblyState = &inputAssembly;
    pipeInfo.pRasterizationState = &raster;
    pipeInfo.pMultisampleState   = &ms;
    pipeInfo.pDepthStencilState  = &depth;
    pipeInfo.pColorBlendState    = &blend;
    pipeInfo.pDynamicState       = &dynState;
    pipeInfo.pViewportState      = &viewport;
    pipeInfo.layout              = m_Layout;
    pipeInfo.renderPass          = renderPass;
    pipeInfo.subpass             = 0;

    if (vkCreateGraphicsPipelines(m_Device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &m_Pipeline) != VK_SUCCESS)
        throw std::runtime_error("SceneRenderer: graphics pipeline creation failed");

    vkDestroyShaderModule(m_Device, vertMod, nullptr);
    vkDestroyShaderModule(m_Device, fragMod, nullptr);

    LAEEB_LOG_INFO("SceneRenderer: unlit pipeline created.");
}

bool SceneRenderer::RecreatePipelineFromSpirV(const std::vector<uint32_t>& vertSpv,
                                              const std::vector<uint32_t>& fragSpv) {
    if (vertSpv.empty() || fragSpv.empty()) {
        LAEEB_LOG_ERROR("SceneRenderer: Cannot reload pipeline - SPIR-V bytecode is empty");
        return false;
    }

    VkShaderModule vertMod = VK_NULL_HANDLE;
    VkShaderModule fragMod = VK_NULL_HANDLE;

    // Create vertex shader module
    VkShaderModuleCreateInfo vertInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    vertInfo.codeSize = vertSpv.size() * sizeof(uint32_t);
    vertInfo.pCode    = vertSpv.data();
    if (vkCreateShaderModule(m_Device, &vertInfo, nullptr, &vertMod) != VK_SUCCESS) {
        LAEEB_LOG_ERROR("SceneRenderer: Failed to create vertex shader module from SPIR-V");
        return false;
    }

    // Create fragment shader module
    VkShaderModuleCreateInfo fragInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    fragInfo.codeSize = fragSpv.size() * sizeof(uint32_t);
    fragInfo.pCode    = fragSpv.data();
    if (vkCreateShaderModule(m_Device, &fragInfo, nullptr, &fragMod) != VK_SUCCESS) {
        LAEEB_LOG_ERROR("SceneRenderer: Failed to create fragment shader module from SPIR-V");
        vkDestroyShaderModule(m_Device, vertMod, nullptr);
        return false;
    }

    // Setup pipeline description
    VkVertexInputBindingDescription binding{};
    binding.binding   = 0;
    binding.stride    = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0].location = 0; attrs[0].binding = 0;
    attrs[0].format   = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset   = offsetof(Vertex, Position);
    attrs[1].location = 1; attrs[1].binding = 0;
    attrs[1].format   = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset   = offsetof(Vertex, Normal);
    attrs[2].location = 2; attrs[2].binding = 0;
    attrs[2].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset   = offsetof(Vertex, UV);

    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount   = 1;
    vertexInput.pVertexBindingDescriptions      = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions    = attrs;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode    = VK_CULL_MODE_BACK_BIT;
    raster.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depth.depthTestEnable  = VK_TRUE;
    depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState blendAtt{};
    blendAtt.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                              VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments    = &blendAtt;

    VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynState{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynState.dynamicStateCount = 2;
    dynState.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1;
    viewport.scissorCount  = 1;

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertMod;
    stages[0].pName  = "main";
    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragMod;
    stages[1].pName  = "main";

    VkGraphicsPipelineCreateInfo pipeInfo{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipeInfo.stageCount          = 2;
    pipeInfo.pStages             = stages;
    pipeInfo.pVertexInputState   = &vertexInput;
    pipeInfo.pInputAssemblyState = &inputAssembly;
    pipeInfo.pRasterizationState = &raster;
    pipeInfo.pMultisampleState   = &ms;
    pipeInfo.pDepthStencilState  = &depth;
    pipeInfo.pColorBlendState    = &blend;
    pipeInfo.pDynamicState       = &dynState;
    pipeInfo.pViewportState      = &viewport;
    pipeInfo.layout              = m_Layout;
    pipeInfo.renderPass          = m_RenderPass;
    pipeInfo.subpass             = 0;

    VkPipeline newPipeline = VK_NULL_HANDLE;
    VkResult res = vkCreateGraphicsPipelines(m_Device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &newPipeline);

    vkDestroyShaderModule(m_Device, vertMod, nullptr);
    vkDestroyShaderModule(m_Device, fragMod, nullptr);

    if (res != VK_SUCCESS) {
        LAEEB_LOG_ERROR("SceneRenderer: Failed to create new graphics pipeline from reloaded shaders! Keeping previous pipeline.");
        return false;
    }

    // Success: wait idle, destroy previous pipeline, swap to new pipeline!
    vkDeviceWaitIdle(m_Device);
    if (m_Pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(m_Device, m_Pipeline, nullptr);
    }
    m_Pipeline = newPipeline;

    LAEEB_LOG_INFO("SceneRenderer: Successfully hot-reloaded Slang graphics pipeline on GPU!");
    return true;
}

// ---------------------------------------------------------------------------
// Memory helpers
// ---------------------------------------------------------------------------
uint32_t SceneRenderer::FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(m_PhysDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
        if ((typeBits & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & props) == props)
            return i;
    throw std::runtime_error("SceneRenderer: no suitable memory type");
}

void SceneRenderer::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                 VkMemoryPropertyFlags props,
                                 VkBuffer& outBuf, VkDeviceMemory& outMem) {
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size        = size;
    info.usage       = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(m_Device, &info, nullptr, &outBuf);

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(m_Device, outBuf, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize  = req.size;
    alloc.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, props);
    vkAllocateMemory(m_Device, &alloc, nullptr, &outMem);
    vkBindBufferMemory(m_Device, outBuf, outMem, 0);
}

// ---------------------------------------------------------------------------
// Mesh upload
// ---------------------------------------------------------------------------
void SceneRenderer::RegisterMesh(const std::string& name, const MeshData& data) {
    if (m_Meshes.count(name)) return; // already registered

    GPUMesh mesh;
    mesh.IndexCount = static_cast<uint32_t>(data.Indices.size());

    // Vertex buffer — host visible for simplicity (Phase 1; staging in later phase)
    VkDeviceSize vSize = data.Vertices.size() * sizeof(Vertex);
    CreateBuffer(vSize,
                 VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 mesh.VertexBuffer, mesh.VertexMemory);
    void* vData;
    vkMapMemory(m_Device, mesh.VertexMemory, 0, vSize, 0, &vData);
    std::memcpy(vData, data.Vertices.data(), static_cast<size_t>(vSize));
    vkUnmapMemory(m_Device, mesh.VertexMemory);

    // Index buffer
    VkDeviceSize iSize = data.Indices.size() * sizeof(uint32_t);
    CreateBuffer(iSize,
                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 mesh.IndexBuffer, mesh.IndexMemory);
    void* iData;
    vkMapMemory(m_Device, mesh.IndexMemory, 0, iSize, 0, &iData);
    std::memcpy(iData, data.Indices.data(), static_cast<size_t>(iSize));
    vkUnmapMemory(m_Device, mesh.IndexMemory);

    m_Meshes[name] = mesh;
    LAEEB_LOG_INFO("SceneRenderer: registered mesh '", name,
                   "' (", data.Vertices.size(), " verts, ", data.Indices.size(), " indices)");
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------
void SceneRenderer::Draw(VkCommandBuffer cmd,
                         const std::string& meshName,
                         const glm::mat4& model,
                         const glm::vec4& color,
                         const glm::mat4& viewProj) {
    auto it = m_Meshes.find(meshName);
    if (it == m_Meshes.end()) return;

    const GPUMesh& mesh = it->second;

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);

    // Push constants
    MeshPushConstants pc;
    pc.ViewProj       = viewProj;
    pc.Model          = model;
    pc.Color          = color;
    pc.DensityScale   = m_DensityScale;
    pc.LightIntensity = m_LightIntensity;
    pc.Roughness      = m_Roughness;
    pc.Padding        = 0.0f;
    vkCmdPushConstants(cmd, m_Layout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(MeshPushConstants), &pc);

    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &mesh.VertexBuffer, &offset);
    vkCmdBindIndexBuffer(cmd, mesh.IndexBuffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, mesh.IndexCount, 1, 0, 0, 0);
}

// ---------------------------------------------------------------------------
// Cleanup
// ---------------------------------------------------------------------------
void SceneRenderer::DestroyMesh(GPUMesh& mesh) {
    if (mesh.VertexBuffer) { vkDestroyBuffer(m_Device, mesh.VertexBuffer, nullptr); mesh.VertexBuffer = VK_NULL_HANDLE; }
    if (mesh.VertexMemory) { vkFreeMemory(m_Device, mesh.VertexMemory, nullptr);    mesh.VertexMemory = VK_NULL_HANDLE; }
    if (mesh.IndexBuffer)  { vkDestroyBuffer(m_Device, mesh.IndexBuffer, nullptr);  mesh.IndexBuffer  = VK_NULL_HANDLE; }
    if (mesh.IndexMemory)  { vkFreeMemory(m_Device, mesh.IndexMemory, nullptr);     mesh.IndexMemory  = VK_NULL_HANDLE; }
}

} // namespace LAEEB
