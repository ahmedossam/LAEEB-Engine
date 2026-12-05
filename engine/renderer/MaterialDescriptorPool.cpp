#include "MaterialDescriptorPool.hpp"

#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace engine::renderer {

MaterialDescriptorPool::MaterialDescriptorPool(VkDevice device) : device_(device) {}

MaterialDescriptorPool::~MaterialDescriptorPool() {
    if (pool_) vkDestroyDescriptorPool(device_, pool_, nullptr);
    if (layout_) vkDestroyDescriptorSetLayout(device_, layout_, nullptr);
}

void MaterialDescriptorPool::initialize(std::uint32_t maxMaterials) {
    VkDescriptorSetLayoutBinding bindings[2]{};
    for (std::uint32_t i = 0; i < 2; ++i) {
        bindings[i].binding = i;
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    VkDescriptorSetLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layoutInfo.bindingCount = 2;
    layoutInfo.pBindings = bindings;
    if (vkCreateDescriptorSetLayout(device_, &layoutInfo, nullptr, &layout_) != VK_SUCCESS)
        throw std::runtime_error("failed to create PBR texture descriptor layout");

    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, maxMaterials * 2};
    VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    poolInfo.maxSets = maxMaterials;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &size;
    if (vkCreateDescriptorPool(device_, &poolInfo, nullptr, &pool_) != VK_SUCCESS)
        throw std::runtime_error("failed to create PBR material descriptor pool");
}

MaterialGpu MaterialDescriptorPool::allocate(std::uint32_t flags, VkImageView base,
                                              VkImageView normal, VkImageView metallicRoughness,
                                              VkImageView ao, VkImageView emissive,
                                              VkSampler sampler) {
    (void)ao;
    (void)emissive;
    VkDescriptorSetAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    allocateInfo.descriptorPool = pool_;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &layout_;

    MaterialGpu result{};
    result.flags = flags;
    if (vkAllocateDescriptorSets(device_, &allocateInfo, &result.descriptorSet) != VK_SUCCESS)
        throw std::runtime_error("failed to allocate PBR material descriptor set");

    // unified_pbr.slang currently consumes baseColor at binding 0 and a normal/metal-rough
    // fallback pair at binding 1. The remaining Substance maps can be added without changing
    // the set contract by extending this layout and the shader together.
    VkDescriptorImageInfo images[2] = {
        {sampler, base, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {sampler, normal != VK_NULL_HANDLE ? normal : metallicRoughness,
         VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}
    };
    VkWriteDescriptorSet writes[2]{};
    for (std::uint32_t i = 0; i < 2; ++i) {
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = result.descriptorSet;
        writes[i].dstBinding = i;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[i].descriptorCount = 1;
        writes[i].pImageInfo = &images[i];
    }
    vkUpdateDescriptorSets(device_, 2, writes, 0, nullptr);
    return result;
}

static std::vector<char> readBytes(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("missing material SPIR-V: " + path);
    const auto size = static_cast<std::size_t>(file.tellg());
    std::vector<char> bytes(size);
    file.seekg(0);
    file.read(bytes.data(), static_cast<std::streamsize>(size));
    return bytes;
}

MaterialPipelineCache::MaterialPipelineCache(VkDevice device, VkRenderPass pass,
                                               VkDescriptorSetLayout textureLayout,
                                               std::string shaderDirectory,
                                               std::string sourceDirectory)
    : device_(device), renderPass_(pass), textureLayout_(textureLayout),
      shaderDirectory_(std::move(shaderDirectory)),
      hotReload_([] {
          if (const char* value = std::getenv("SLANGC_PATH")) return std::filesystem::path(value);
#if defined(_WIN32)
          return std::filesystem::path("slangc.exe");
#else
          return std::filesystem::path("slangc");
#endif
      }()) {
    VkDescriptorSetLayoutBinding materialBinding{};
    materialBinding.binding = 0;
    materialBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    materialBinding.descriptorCount = 1;
    materialBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo materialInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    materialInfo.bindingCount = 1;
    materialInfo.pBindings = &materialBinding;
    if (vkCreateDescriptorSetLayout(device_, &materialInfo, nullptr, &materialDataLayout_) != VK_SUCCESS)
        throw std::runtime_error("failed to create PBR material data layout");

    VkDescriptorSetLayoutBinding cameraBinding{};
    cameraBinding.binding = 0;
    cameraBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    cameraBinding.descriptorCount = 1;
    cameraBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    VkDescriptorSetLayout cameraLayout{};
    VkDescriptorSetLayoutCreateInfo cameraInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    cameraInfo.bindingCount = 1;
    cameraInfo.pBindings = &cameraBinding;
    if (vkCreateDescriptorSetLayout(device_, &cameraInfo, nullptr, &cameraLayout) != VK_SUCCESS)
        throw std::runtime_error("failed to create camera descriptor layout");

    VkDescriptorSetLayout sets[] = {cameraLayout, materialDataLayout_, textureLayout_};
    VkPipelineLayoutCreateInfo pipelineInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pipelineInfo.setLayoutCount = 3;
    pipelineInfo.pSetLayouts = sets;
    if (vkCreatePipelineLayout(device_, &pipelineInfo, nullptr, &pipelineLayout_) != VK_SUCCESS) {
        vkDestroyDescriptorSetLayout(device_, cameraLayout, nullptr);
        throw std::runtime_error("failed to create unified PBR pipeline layout");
    }
    vkDestroyDescriptorSetLayout(device_, cameraLayout, nullptr);

    if (sourceDirectory.empty()) sourceDirectory = "assets/shaders/material";
    hotReload_.addProgram("unified_pbr_vertex", sourceDirectory + "/unified_pbr.slang",
                          shaderDirectory_ + "/unified_pbr.slang.vert.spv",
                          "vertexMain", "vertex");
    hotReload_.addProgram("unified_pbr_fragment", sourceDirectory + "/unified_pbr.slang",
                          shaderDirectory_ + "/unified_pbr.slang.frag.spv",
                          "fragmentMain", "fragment");
}

MaterialPipelineCache::~MaterialPipelineCache() {
    for (auto& [flags, pipeline] : variants_) {
        (void)flags;
        if (pipeline) vkDestroyPipeline(device_, pipeline, nullptr);
    }
    if (pipelineLayout_) vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
    if (materialDataLayout_) vkDestroyDescriptorSetLayout(device_, materialDataLayout_, nullptr);
}

VkShaderModule MaterialPipelineCache::load(const std::string& path) const {
    const auto bytes = readBytes(path);
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = bytes.size();
    info.pCode = reinterpret_cast<const std::uint32_t*>(bytes.data());
    VkShaderModule module{};
    if (vkCreateShaderModule(device_, &info, nullptr, &module) != VK_SUCCESS)
        throw std::runtime_error("failed to create material shader module: " + path);
    return module;
}

VkPipeline MaterialPipelineCache::create(std::uint32_t flags) {
    (void)flags;
    VkShaderModule vertex = load(shaderDirectory_ + "/unified_pbr.slang.vert.spv");
    VkShaderModule fragment = load(shaderDirectory_ + "/unified_pbr.slang.frag.spv");
    VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                               {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vertex; stages[0].pName = "vertexMain";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = fragment; stages[1].pName = "fragmentMain";
    VkVertexInputBindingDescription binding{0, sizeof(float) * 8, VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attributes[3]{{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
                                                     {1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12},
                                                     {2, 0, VK_FORMAT_R32G32_SFLOAT, 24}};
    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1; vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3; vertexInput.pVertexAttributeDescriptions = attributes;
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1; viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL; raster.cullMode = VK_CULL_MODE_BACK_BIT;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blend{}; blend.blendEnable = VK_TRUE;
    blend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend.colorBlendOp = VK_BLEND_OP_ADD; blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; blend.alphaBlendOp = VK_BLEND_OP_ADD; blend.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo color{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    color.attachmentCount = 1; color.pAttachments = &blend;
    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2; dynamic.pDynamicStates = dynamicStates;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = 2; info.pStages = stages; info.pVertexInputState = &vertexInput; info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport; info.pRasterizationState = &raster; info.pMultisampleState = &multisample;
    info.pColorBlendState = &color; info.pDynamicState = &dynamic; info.layout = pipelineLayout_; info.renderPass = renderPass_;
    VkPipeline pipeline{};
    const VkResult result = vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline);
    vkDestroyShaderModule(device_, vertex, nullptr); vkDestroyShaderModule(device_, fragment, nullptr);
    if (result != VK_SUCCESS) throw std::runtime_error("failed to create unified PBR graphics pipeline");
    return pipeline;
}

VkPipeline MaterialPipelineCache::get(std::uint32_t flags) {
    if (const auto it = variants_.find(flags); it != variants_.end()) return it->second;
    const auto pipeline = create(flags);
    variants_.emplace(flags, pipeline);
    return pipeline;
}

void MaterialPipelineCache::invalidatePipelines() {
    for (auto& [flags, pipeline] : variants_) {
        (void)flags;
        if (pipeline) vkDestroyPipeline(device_, pipeline, nullptr);
    }
    variants_.clear();
}

void MaterialPipelineCache::pollHotReload() {
    if (hotReload_.poll() == 0) return;
    vkDeviceWaitIdle(device_);
    invalidatePipelines();
}

void MaterialPipelineCache::bind(VkCommandBuffer commandBuffer, std::uint32_t flags,
                                 VkDescriptorSet cameraSet, VkDescriptorSet materialDataSet,
                                 const MaterialGpu& material) const {
    const auto it = variants_.find(flags);
    if (it == variants_.end()) return;
    VkDescriptorSet sets[] = {cameraSet, materialDataSet, material.descriptorSet};
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, it->second);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout_, 0, 3, sets, 0, nullptr);
}

} // namespace engine::renderer
