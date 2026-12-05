#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
namespace engine::renderer {
struct ScreenSpacePushConstants {
    float inverseProjection[16]{};
    float projection[16]{};
    float cameraPosition[3]{};
    float maxDistance = 32.0f;
    float stride = 0.08f;
    float thickness = 0.15f;
    float pyroDensityScale = 1.0f;
};
class ScreenSpaceEffects {
public:
    static void transitionForCompute(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.oldLayout=oldLayout; b.newLayout=VK_IMAGE_LAYOUT_GENERAL;
        b.srcAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
        b.dstAccessMask=VK_ACCESS_SHADER_WRITE_BIT;
        b.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        b.image=image; b.subresourceRange.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT; b.subresourceRange.levelCount=1; b.subresourceRange.layerCount=1;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,nullptr,0,nullptr,1,&b);
    }
    static void transitionForFragment(VkCommandBuffer cmd, VkImage image) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.oldLayout=VK_IMAGE_LAYOUT_GENERAL; b.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        b.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        b.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        b.image=image; b.subresourceRange.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT; b.subresourceRange.levelCount=1; b.subresourceRange.layerCount=1;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&b);
    }
    static void recordComposite(VkCommandBuffer cmd, VkPipeline pipeline, VkPipelineLayout layout,
                                VkDescriptorSet descriptors, VkExtent2D extent,
                                const ScreenSpacePushConstants& constants) {
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&descriptors,0,nullptr);
        VkViewport vp{0,0,float(extent.width),float(extent.height),0,1}; VkRect2D sc{{0,0},extent};
        vkCmdSetViewport(cmd,0,1,&vp); vkCmdSetScissor(cmd,0,1,&sc);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(constants),&constants);
        vkCmdDraw(cmd,3,1,0,0);
    }
};
}
