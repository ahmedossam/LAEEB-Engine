#include "GpuSimulation.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace engine::renderer {

GpuSimulation::GpuSimulation(VkPhysicalDevice physicalDevice, VkDevice device, VkCommandPool commandPool,
                             VkQueue computeQueue, std::string shaderDirectory)
    : physicalDevice_(physicalDevice), device_(device), commandPool_(commandPool),
      computeQueue_(computeQueue), shaderDirectory_(std::move(shaderDirectory)) {}

GpuSimulation::~GpuSimulation() {
    if (device_ == VK_NULL_HANDLE) return;
    vkDeviceWaitIdle(device_);
    if (rayPipeline_ != VK_NULL_HANDLE) vkDestroyPipeline(device_, rayPipeline_, nullptr);
    if (rayPipelineLayout_ != VK_NULL_HANDLE) vkDestroyPipelineLayout(device_, rayPipelineLayout_, nullptr);
    if (rayLayout_ != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device_, rayLayout_, nullptr);
    if (volumeSampler_ != VK_NULL_HANDLE) vkDestroySampler(device_, volumeSampler_, nullptr);
    if (particlePipeline_ != VK_NULL_HANDLE) vkDestroyPipeline(device_, particlePipeline_, nullptr);
    if (pyroPipeline_ != VK_NULL_HANDLE) vkDestroyPipeline(device_, pyroPipeline_, nullptr);
    if (particlePipelineLayout_ != VK_NULL_HANDLE) vkDestroyPipelineLayout(device_, particlePipelineLayout_, nullptr);
    if (pyroPipelineLayout_ != VK_NULL_HANDLE) vkDestroyPipelineLayout(device_, pyroPipelineLayout_, nullptr);
    if (particleLayout_ != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device_, particleLayout_, nullptr);
    if (pyroLayout_ != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device_, pyroLayout_, nullptr);
    if (descriptorPool_ != VK_NULL_HANDLE) vkDestroyDescriptorPool(device_, descriptorPool_, nullptr);
    destroyBuffer(particleBuffer_);
    destroyImage(density_); destroyImage(temperature_); destroyImage(fuel_); destroyImage(velocity_); destroyImage(occupancy_);
}

std::vector<char> GpuSimulation::readShader(const std::string& name) const {
    std::ifstream file(shaderDirectory_ + "/" + name, std::ios::ate | std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open shader: " + shaderDirectory_ + "/" + name);
    const auto size = static_cast<std::size_t>(file.tellg());
    std::vector<char> code(size);
    file.seekg(0); file.read(code.data(), static_cast<std::streamsize>(size));
    return code;
}

VkShaderModule GpuSimulation::createShaderModule(const std::vector<char>& code) const {
    if (code.size() % 4 != 0) throw std::runtime_error("SPIR-V code is not aligned");
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const std::uint32_t*>(code.data());
    VkShaderModule module = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device_, &info, nullptr, &module) != VK_SUCCESS)
        throw std::runtime_error("Failed to create shader module");
    return module;
}

std::uint32_t GpuSimulation::findMemoryType(std::uint32_t filter, VkMemoryPropertyFlags properties) const {
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memory);
    for (std::uint32_t i = 0; i < memory.memoryTypeCount; ++i)
        if ((filter & (1u << i)) && (memory.memoryTypes[i].propertyFlags & properties) == properties) return i;
    throw std::runtime_error("No compatible Vulkan memory type");
}

GpuSimulation::Buffer GpuSimulation::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                                    VkMemoryPropertyFlags properties) const {
    Buffer result;
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size; info.usage = usage; info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(device_, &info, nullptr, &result.buffer) != VK_SUCCESS) throw std::runtime_error("Failed to create GPU buffer");
    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device_, result.buffer, &requirements);
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, properties);
    if (vkAllocateMemory(device_, &allocation, nullptr, &result.memory) != VK_SUCCESS) throw std::runtime_error("Failed to allocate GPU buffer memory");
    vkBindBufferMemory(device_, result.buffer, result.memory, 0);
    return result;
}

GpuSimulation::Image3D GpuSimulation::createImage3D(VkFormat format, std::uint32_t resolution, VkImageUsageFlags usage) const {
    Image3D result;
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_3D; info.format = format;
    info.extent = {resolution, resolution, resolution}; info.mipLevels = 1; info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT; info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = usage; info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(device_, &info, nullptr, &result.image) != VK_SUCCESS) throw std::runtime_error("Failed to create 3D image");
    VkMemoryRequirements requirements{}; vkGetImageMemoryRequirements(device_, result.image, &requirements);
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(device_, &allocation, nullptr, &result.memory) != VK_SUCCESS) throw std::runtime_error("Failed to allocate 3D image memory");
    vkBindImageMemory(device_, result.image, result.memory, 0);
    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = result.image; view.viewType = VK_IMAGE_VIEW_TYPE_3D; view.format = format;
    view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; view.subresourceRange.levelCount = 1; view.subresourceRange.layerCount = 1;
    if (vkCreateImageView(device_, &view, nullptr, &result.view) != VK_SUCCESS) throw std::runtime_error("Failed to create 3D image view");
    return result;
}

void GpuSimulation::destroyBuffer(Buffer& buffer) {
    if (buffer.buffer != VK_NULL_HANDLE) vkDestroyBuffer(device_, buffer.buffer, nullptr);
    if (buffer.memory != VK_NULL_HANDLE) vkFreeMemory(device_, buffer.memory, nullptr);
    buffer = {};
}

void GpuSimulation::destroyImage(Image3D& image) {
    if (image.view != VK_NULL_HANDLE) vkDestroyImageView(device_, image.view, nullptr);
    if (image.image != VK_NULL_HANDLE) vkDestroyImage(device_, image.image, nullptr);
    if (image.memory != VK_NULL_HANDLE) vkFreeMemory(device_, image.memory, nullptr);
    image = {};
}

void GpuSimulation::initialize(std::uint32_t maxParticles, std::uint32_t resolution) {
    resolution_ = resolution;
    createParticleResources(maxParticles);
    createPyroResources(resolution);
    createRayDescriptorResources();
    createDescriptorSets();
    createParticlePipeline();
    createPyroPipeline();
}

void GpuSimulation::createParticleResources(std::uint32_t maxParticles) {
    particleBuffer_ = createBuffer(sizeof(GpuParticle) * maxParticles,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = 1; layout.pBindings = &binding;
    if (vkCreateDescriptorSetLayout(device_, &layout, nullptr, &particleLayout_) != VK_SUCCESS) throw std::runtime_error("Failed particle descriptor layout");
}

void GpuSimulation::createPyroResources(std::uint32_t resolution) {
    const auto usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    density_ = createImage3D(VK_FORMAT_R16_SFLOAT, resolution, usage);
    temperature_ = createImage3D(VK_FORMAT_R16_SFLOAT, resolution, usage);
    fuel_ = createImage3D(VK_FORMAT_R16_SFLOAT, resolution, usage);
    velocity_ = createImage3D(VK_FORMAT_R16G16B16A16_SFLOAT, resolution, usage);
    occupancy_ = createImage3D(VK_FORMAT_R16_SFLOAT, std::max(1u, (resolution + 7u) / 8u), usage);
    std::vector<VkDescriptorSetLayoutBinding> bindings;
    for (std::uint32_t i = 0; i < 4; ++i) bindings.push_back({i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = static_cast<std::uint32_t>(bindings.size()); layout.pBindings = bindings.data();
    if (vkCreateDescriptorSetLayout(device_, &layout, nullptr, &pyroLayout_) != VK_SUCCESS) throw std::runtime_error("Failed Pyro descriptor layout");
    VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sampler.magFilter = VK_FILTER_LINEAR; sampler.minFilter = VK_FILTER_LINEAR;
    sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.maxLod = 1.0f;
    if (vkCreateSampler(device_, &sampler, nullptr, &volumeSampler_) != VK_SUCCESS) throw std::runtime_error("Failed volume sampler");
}

void GpuSimulation::createRayDescriptorResources() {
    std::array<VkDescriptorSetLayoutBinding, 3> bindings = {
        VkDescriptorSetLayoutBinding{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        VkDescriptorSetLayoutBinding{1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        VkDescriptorSetLayoutBinding{2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = static_cast<std::uint32_t>(bindings.size()); layout.pBindings = bindings.data();
    if (vkCreateDescriptorSetLayout(device_, &layout, nullptr, &rayLayout_) != VK_SUCCESS) throw std::runtime_error("Failed ray descriptor layout");
}

void GpuSimulation::createDescriptorSets() {
    const std::array<VkDescriptorPoolSize, 3> poolSizes = {
        VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1},
        VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 4},
        VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3}
    };
    VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pool.maxSets = 3;
    pool.poolSizeCount = static_cast<std::uint32_t>(poolSizes.size());
    pool.pPoolSizes = poolSizes.data();
    if (vkCreateDescriptorPool(device_, &pool, nullptr, &descriptorPool_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create GPU descriptor pool");

    const std::array<VkDescriptorSetLayout, 3> layouts = {particleLayout_, pyroLayout_, rayLayout_};
    std::array<VkDescriptorSet, 3> sets{};
    VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    allocation.descriptorPool = descriptorPool_;
    allocation.descriptorSetCount = static_cast<std::uint32_t>(layouts.size());
    allocation.pSetLayouts = layouts.data();
    if (vkAllocateDescriptorSets(device_, &allocation, sets.data()) != VK_SUCCESS)
        throw std::runtime_error("Failed to allocate GPU descriptor sets");
    particleDescriptorSet_ = sets[0];
    pyroDescriptorSet_ = sets[1];
    rayDescriptorSet_ = sets[2];

    VkDescriptorBufferInfo particleBufferInfo{particleBuffer_.buffer, 0, VK_WHOLE_SIZE};
    VkWriteDescriptorSet particleWrite{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    particleWrite.dstSet = particleDescriptorSet_;
    particleWrite.dstBinding = 0;
    particleWrite.descriptorCount = 1;
    particleWrite.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    particleWrite.pBufferInfo = &particleBufferInfo;

    const std::array<VkDescriptorImageInfo, 4> images = {
        VkDescriptorImageInfo{VK_NULL_HANDLE, density_.view, VK_IMAGE_LAYOUT_GENERAL},
        VkDescriptorImageInfo{VK_NULL_HANDLE, temperature_.view, VK_IMAGE_LAYOUT_GENERAL},
        VkDescriptorImageInfo{VK_NULL_HANDLE, fuel_.view, VK_IMAGE_LAYOUT_GENERAL},
        VkDescriptorImageInfo{VK_NULL_HANDLE, velocity_.view, VK_IMAGE_LAYOUT_GENERAL}
    };
    std::array<VkWriteDescriptorSet, 4> pyroWrites{};
    for (std::uint32_t i = 0; i < 4; ++i) {
        pyroWrites[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        pyroWrites[i].dstSet = pyroDescriptorSet_;
        pyroWrites[i].dstBinding = i;
        pyroWrites[i].descriptorCount = 1;
        pyroWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        pyroWrites[i].pImageInfo = &images[i];
    }
    vkUpdateDescriptorSets(device_, 1, &particleWrite, 0, nullptr);
    vkUpdateDescriptorSets(device_, static_cast<std::uint32_t>(pyroWrites.size()), pyroWrites.data(), 0, nullptr);
    std::array<VkDescriptorImageInfo, 3> rayImages = {
        VkDescriptorImageInfo{volumeSampler_, density_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        VkDescriptorImageInfo{volumeSampler_, temperature_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        VkDescriptorImageInfo{volumeSampler_, occupancy_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}
    };
    std::array<VkWriteDescriptorSet, 3> rayWrites{};
    for (std::uint32_t i = 0; i < 3; ++i) {
        rayWrites[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        rayWrites[i].dstSet = rayDescriptorSet_; rayWrites[i].dstBinding = i;
        rayWrites[i].descriptorCount = 1; rayWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        rayWrites[i].pImageInfo = &rayImages[i];
    }
    vkUpdateDescriptorSets(device_, static_cast<std::uint32_t>(rayWrites.size()), rayWrites.data(), 0, nullptr);
}

void GpuSimulation::createParticlePipeline() {
    const auto code = readShader("particle_update.comp.spv");
    VkShaderModule module = createShaderModule(code);
    VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0, 32};
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layout.setLayoutCount = 1; layout.pSetLayouts = &particleLayout_; layout.pushConstantRangeCount = 1; layout.pPushConstantRanges = &push;
    if (vkCreatePipelineLayout(device_, &layout, nullptr, &particlePipelineLayout_) != VK_SUCCESS) throw std::runtime_error("Failed particle pipeline layout");
    VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; stage.module = module; stage.pName = "main";
    VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; info.stage = stage; info.layout = particlePipelineLayout_;
    if (vkCreateComputePipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &particlePipeline_) != VK_SUCCESS) throw std::runtime_error("Failed particle compute pipeline");
    vkDestroyShaderModule(device_, module, nullptr);
}

void GpuSimulation::createPyroPipeline() {
    const auto code = readShader("pyro_buoyancy_dissipation.comp.spv");
    VkShaderModule module = createShaderModule(code);
    VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0, 32};
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layout.setLayoutCount = 1; layout.pSetLayouts = &pyroLayout_; layout.pushConstantRangeCount = 1; layout.pPushConstantRanges = &push;
    if (vkCreatePipelineLayout(device_, &layout, nullptr, &pyroPipelineLayout_) != VK_SUCCESS) throw std::runtime_error("Failed Pyro pipeline layout");
    VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; stage.module = module; stage.pName = "main";
    VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; info.stage = stage; info.layout = pyroPipelineLayout_;
    if (vkCreateComputePipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &pyroPipeline_) != VK_SUCCESS) throw std::runtime_error("Failed Pyro compute pipeline");
    vkDestroyShaderModule(device_, module, nullptr);
}

void GpuSimulation::createRayMarchingPipeline(VkRenderPass renderPass) {
    const auto vertexCode = readShader("pyro_raymarch.vert.spv");
    const auto fragmentCode = readShader("pyro_raymarch.frag.spv");
    VkShaderModule vertexModule = createShaderModule(vertexCode);
    VkShaderModule fragmentModule = createShaderModule(fragmentCode);

    VkPushConstantRange push{VK_SHADER_STAGE_FRAGMENT_BIT, 0, 112};
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layout.setLayoutCount = 1; layout.pSetLayouts = &rayLayout_;
    layout.pushConstantRangeCount = 1; layout.pPushConstantRanges = &push;
    if (vkCreatePipelineLayout(device_, &layout, nullptr, &rayPipelineLayout_) != VK_SUCCESS)
        throw std::runtime_error("Failed Ray Marching pipeline layout");

    VkPipelineShaderStageCreateInfo stages[2] = {
        VkPipelineShaderStageCreateInfo{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
        VkPipelineShaderStageCreateInfo{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}
    };
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vertexModule; stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = fragmentModule; stages[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1; viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL; raster.lineWidth = 1.0f; raster.cullMode = VK_CULL_MODE_NONE; raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.blendEnable = VK_TRUE;
    blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1; blend.pAttachments = &blendAttachment;
    const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2; dynamic.pDynamicStates = dynamicStates;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = 2; info.pStages = stages;
    info.pVertexInputState = &vertexInput; info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport; info.pRasterizationState = &raster;
    info.pMultisampleState = &multisample; info.pColorBlendState = &blend; info.pDynamicState = &dynamic;
    info.layout = rayPipelineLayout_; info.renderPass = renderPass; info.subpass = 0;
    if (vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &rayPipeline_) != VK_SUCCESS)
        throw std::runtime_error("Failed Ray Marching graphics pipeline");
    vkDestroyShaderModule(device_, vertexModule, nullptr);
    vkDestroyShaderModule(device_, fragmentModule, nullptr);
}

void GpuSimulation::recordRayMarching(VkCommandBuffer commandBuffer, VkExtent2D extent) {
    if (rayPipeline_ == VK_NULL_HANDLE) return;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, rayPipeline_);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, rayPipelineLayout_, 0, 1, &rayDescriptorSet_, 0, nullptr);
    VkViewport viewport{0.0f, 0.0f, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
    struct VolumePush {
        float inverseViewProjection[16]; float cameraPosition[3]; float stepSize;
        float boxMin[3]; float densityScale; float boxMax[3]; float temperatureScale;
    } push{};
    push.inverseViewProjection[0] = 1.0f; push.inverseViewProjection[5] = 1.0f; push.inverseViewProjection[10] = 1.0f; push.inverseViewProjection[15] = 1.0f;
    push.cameraPosition[0] = 0.5f; push.cameraPosition[1] = 0.5f; push.cameraPosition[2] = -2.0f;
    push.stepSize = 0.015f; push.densityScale = 2.0f; push.temperatureScale = 0.25f;
    push.boxMin[0] = 0.0f; push.boxMin[1] = 0.0f; push.boxMin[2] = 0.0f;
    push.boxMax[0] = 1.0f; push.boxMax[1] = 1.0f; push.boxMax[2] = 1.0f;
    vkCmdPushConstants(commandBuffer, rayPipelineLayout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);
}

void GpuSimulation::preparePyroForCompute(VkCommandBuffer commandBuffer) {
    std::array<VkImageMemoryBarrier, 4> barriers{};
    const std::array<VkImage, 4> images = {density_.image, temperature_.image, fuel_.image, velocity_.image};
    for (std::uint32_t i = 0; i < 4; ++i) {
        barriers[i].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barriers[i].oldLayout = pyroHasBeenPresented_ ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
        barriers[i].newLayout = VK_IMAGE_LAYOUT_GENERAL;
        barriers[i].srcAccessMask = pyroHasBeenPresented_ ? VK_ACCESS_SHADER_READ_BIT : 0;
        barriers[i].dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT;
        barriers[i].image = images[i];
        barriers[i].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barriers[i].subresourceRange.levelCount = 1;
        barriers[i].subresourceRange.layerCount = 1;
    }
    vkCmdPipelineBarrier(commandBuffer,
        pyroHasBeenPresented_ ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr,
        static_cast<std::uint32_t>(barriers.size()), barriers.data());
}

void GpuSimulation::preparePyroForGraphics(VkCommandBuffer commandBuffer) {
    std::array<VkImageMemoryBarrier, 4> barriers{};
    const std::array<VkImage, 4> images = {density_.image, temperature_.image, fuel_.image, velocity_.image};
    for (std::uint32_t i = 0; i < 4; ++i) {
        barriers[i].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barriers[i].oldLayout = VK_IMAGE_LAYOUT_GENERAL;
        barriers[i].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barriers[i].srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT;
        barriers[i].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        barriers[i].image = images[i];
        barriers[i].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barriers[i].subresourceRange.levelCount = 1;
        barriers[i].subresourceRange.layerCount = 1;
    }
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr,
        static_cast<std::uint32_t>(barriers.size()), barriers.data());
    pyroHasBeenPresented_ = true;
}

void GpuSimulation::recordCompute(VkCommandBuffer commandBuffer, float dt, std::uint32_t particleCount) {
    if (particlePipeline_ == VK_NULL_HANDLE) return;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, particlePipeline_);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, particlePipelineLayout_, 0, 1, &particleDescriptorSet_, 0, nullptr);
    struct Push { float dt; float acceleration[3]; std::uint32_t count; } push{dt, {0.0f, -9.81f, 0.0f}, particleCount};
    vkCmdPushConstants(commandBuffer, particlePipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
    vkCmdDispatch(commandBuffer, (particleCount + 255) / 256, 1, 1);
}

void GpuSimulation::recordPyro(VkCommandBuffer commandBuffer, float dt) {
    if (pyroPipeline_ == VK_NULL_HANDLE) return;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pyroPipeline_);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pyroPipelineLayout_, 0, 1, &pyroDescriptorSet_, 0, nullptr);
    struct Push { float dt; float buoyancy; float dissipation; float ignition; int resolution[3]; } push{dt, 0.8f, 0.15f, 1.0f, {static_cast<int>(resolution_), static_cast<int>(resolution_), static_cast<int>(resolution_)}};
    vkCmdPushConstants(commandBuffer, pyroPipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
    const auto groups = (resolution_ + 7) / 8;
    vkCmdDispatch(commandBuffer, groups, groups, groups);
}

} // namespace engine::renderer
