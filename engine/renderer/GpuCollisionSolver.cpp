#include "GpuCollisionSolver.hpp"

#include <array>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace engine::renderer {

GpuCollisionSolver::GpuCollisionSolver(VkPhysicalDevice physicalDevice, VkDevice device, std::string shaderDirectory)
    : physicalDevice_(physicalDevice), device_(device), shaderDirectory_(std::move(shaderDirectory)) {}

GpuCollisionSolver::~GpuCollisionSolver() {
    if (device_ == VK_NULL_HANDLE) return;
    if (pipeline_ != VK_NULL_HANDLE) vkDestroyPipeline(device_, pipeline_, nullptr);
    if (pipelineLayout_ != VK_NULL_HANDLE) vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
    if (descriptorPool_ != VK_NULL_HANDLE) vkDestroyDescriptorPool(device_, descriptorPool_, nullptr);
    if (layout_ != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device_, layout_, nullptr);
    if (colliderBuffer_.buffer != VK_NULL_HANDLE) vkDestroyBuffer(device_, colliderBuffer_.buffer, nullptr);
    if (colliderBuffer_.memory != VK_NULL_HANDLE) vkFreeMemory(device_, colliderBuffer_.memory, nullptr);
}

std::vector<char> GpuCollisionSolver::readShader() const {
    std::ifstream file(shaderDirectory_ + "/particle_collision.comp.spv", std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("Cannot open particle collision shader");
    const auto size = static_cast<std::size_t>(file.tellg());
    std::vector<char> code(size);
    file.seekg(0); file.read(code.data(), static_cast<std::streamsize>(size));
    return code;
}

VkShaderModule GpuCollisionSolver::createShaderModule(const std::vector<char>& code) const {
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const std::uint32_t*>(code.data());
    VkShaderModule module = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device_, &info, nullptr, &module) != VK_SUCCESS)
        throw std::runtime_error("Cannot create particle collision shader module");
    return module;
}

std::uint32_t GpuCollisionSolver::findMemoryType(std::uint32_t filter, VkMemoryPropertyFlags properties) const {
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memory);
    for (std::uint32_t i = 0; i < memory.memoryTypeCount; ++i)
        if ((filter & (1u << i)) && (memory.memoryTypes[i].propertyFlags & properties) == properties) return i;
    throw std::runtime_error("No compatible collider memory type");
}

GpuCollisionSolver::Buffer GpuCollisionSolver::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                                              VkMemoryPropertyFlags properties) const {
    Buffer result;
    VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    buffer.size = size; buffer.usage = usage; buffer.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(device_, &buffer, nullptr, &result.buffer) != VK_SUCCESS) throw std::runtime_error("Cannot create collider buffer");
    VkMemoryRequirements requirements{}; vkGetBufferMemoryRequirements(device_, result.buffer, &requirements);
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, properties);
    if (vkAllocateMemory(device_, &allocation, nullptr, &result.memory) != VK_SUCCESS) throw std::runtime_error("Cannot allocate collider buffer");
    vkBindBufferMemory(device_, result.buffer, result.memory, 0);
    return result;
}

void GpuCollisionSolver::initialize(VkBuffer particleBuffer, std::uint32_t maxColliders) {
    colliderBuffer_ = createBuffer(sizeof(GpuCollider) * maxColliders,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    std::array<VkDescriptorSetLayoutBinding, 2> bindings = {
        VkDescriptorSetLayoutBinding{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        VkDescriptorSetLayoutBinding{1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = static_cast<std::uint32_t>(bindings.size()); layout.pBindings = bindings.data();
    if (vkCreateDescriptorSetLayout(device_, &layout, nullptr, &layout_) != VK_SUCCESS) throw std::runtime_error("Cannot create collision descriptor layout");
    std::array<VkDescriptorPoolSize, 1> sizes = {VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2}};
    VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pool.maxSets = 1; pool.poolSizeCount = 1; pool.pPoolSizes = sizes.data();
    if (vkCreateDescriptorPool(device_, &pool, nullptr, &descriptorPool_) != VK_SUCCESS) throw std::runtime_error("Cannot create collision descriptor pool");
    VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    allocation.descriptorPool = descriptorPool_; allocation.descriptorSetCount = 1; allocation.pSetLayouts = &layout_;
    if (vkAllocateDescriptorSets(device_, &allocation, &descriptorSet_) != VK_SUCCESS) throw std::runtime_error("Cannot allocate collision descriptor set");
    VkDescriptorBufferInfo particleInfo{particleBuffer, 0, VK_WHOLE_SIZE};
    VkDescriptorBufferInfo colliderInfo{colliderBuffer_.buffer, 0, VK_WHOLE_SIZE};
    std::array<VkWriteDescriptorSet, 2> writes{};
    writes[0] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; writes[0].dstSet = descriptorSet_; writes[0].dstBinding = 0; writes[0].descriptorCount = 1; writes[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; writes[0].pBufferInfo = &particleInfo;
    writes[1] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; writes[1].dstSet = descriptorSet_; writes[1].dstBinding = 1; writes[1].descriptorCount = 1; writes[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; writes[1].pBufferInfo = &colliderInfo;
    vkUpdateDescriptorSets(device_, static_cast<std::uint32_t>(writes.size()), writes.data(), 0, nullptr);
    VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkPipelineLayoutCreateInfo pipelineLayout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pipelineLayout.setLayoutCount = 1; pipelineLayout.pSetLayouts = &layout_; pipelineLayout.pushConstantRangeCount = 1; pipelineLayout.pPushConstantRanges = &push;
    if (vkCreatePipelineLayout(device_, &pipelineLayout, nullptr, &pipelineLayout_) != VK_SUCCESS) throw std::runtime_error("Cannot create collision pipeline layout");
    const auto code = readShader(); VkShaderModule module = createShaderModule(code);
    VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; stage.module = module; stage.pName = "main";
    VkComputePipelineCreateInfo compute{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; compute.stage = stage; compute.layout = pipelineLayout_;
    if (vkCreateComputePipelines(device_, VK_NULL_HANDLE, 1, &compute, nullptr, &pipeline_) != VK_SUCCESS) throw std::runtime_error("Cannot create collision pipeline");
    vkDestroyShaderModule(device_, module, nullptr);
}

void GpuCollisionSolver::setColliders(const std::vector<GpuCollider>& colliders) {
    colliderCount_ = static_cast<std::uint32_t>(colliders.size());
    void* mapped = nullptr;
    vkMapMemory(device_, colliderBuffer_.memory, 0, sizeof(GpuCollider) * colliders.size(), 0, &mapped);
    std::memcpy(mapped, colliders.data(), sizeof(GpuCollider) * colliders.size());
    vkUnmapMemory(device_, colliderBuffer_.memory);
}

void GpuCollisionSolver::record(VkCommandBuffer commandBuffer, VkBuffer particleBuffer,
                                std::uint32_t particleCount, float dt, float particleRadius) {
    (void)particleBuffer;
    if (pipeline_ == VK_NULL_HANDLE || colliderCount_ == 0) return;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout_, 0, 1, &descriptorSet_, 0, nullptr);
    struct Push { float dt; std::uint32_t particleCount; std::uint32_t colliderCount; float particleRadius; } push{dt, particleCount, colliderCount_, particleRadius};
    vkCmdPushConstants(commandBuffer, pipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
    vkCmdDispatch(commandBuffer, (particleCount + 255) / 256, 1, 1);
}

} // namespace engine::renderer
