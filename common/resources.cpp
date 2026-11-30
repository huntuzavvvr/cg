#include "resources.hpp"
#include <stdexcept>
#include <memory>
#if CG_LAB_LEVEL >= 3
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#endif

namespace resources {
void immediate(const std::function<void(VkCommandBuffer)>& commands) {
    auto& c=graphics::internal::context;
    VkCommandPool pool{};
    const VkCommandPoolCreateInfo pi{.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.flags=VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,.queueFamilyIndex=c.graphics_queue_index};
    graphics::check(vkCreateCommandPool(c.device,&pi,nullptr,&pool),"create upload pool");
    try {
        VkCommandBuffer command{};
        const VkCommandBufferAllocateInfo ai{.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
        graphics::check(vkAllocateCommandBuffers(c.device,&ai,&command),"allocate upload command");
        const VkCommandBufferBeginInfo bi{.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
        graphics::check(vkBeginCommandBuffer(command,&bi),"begin upload");
        commands(command);
        graphics::check(vkEndCommandBuffer(command),"end upload");
        const VkSubmitInfo si{.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&command};
        graphics::check(vkQueueSubmit(c.graphics_queue,1,&si,VK_NULL_HANDLE),"submit upload");
        graphics::check(vkQueueWaitIdle(c.graphics_queue),"wait upload");
    } catch (...) { vkDestroyCommandPool(c.device,pool,nullptr); throw; }
    vkDestroyCommandPool(c.device,pool,nullptr);
}

graphics::Buffer deviceBuffer(VkDeviceSize size,VkBufferUsageFlags usage,const void* data) {
    auto& c=graphics::internal::context;
    auto staging=graphics::createBuffer(size,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,data);
    graphics::Buffer result{}; result.size=size;
    try {
        const VkBufferCreateInfo bi{.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=size,.usage=usage|VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
        const VmaAllocationCreateInfo ai{.usage=VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,.requiredFlags=VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT};
        graphics::check(vmaCreateBuffer(c.allocator,&bi,&ai,&result.handle,&result.allocation,nullptr),"create GPU buffer");
        immediate([&](VkCommandBuffer command) {
            const VkBufferCopy region{0,0,size};
            vkCmdCopyBuffer(command,staging.handle,result.handle,1,&region);
            const VkBufferMemoryBarrier barrier{
                .sType=VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
                .srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
                .dstAccessMask=VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT|VK_ACCESS_INDEX_READ_BIT,
                .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
                .buffer=result.handle,.size=VK_WHOLE_SIZE,
            };
            vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,0,0,nullptr,1,&barrier,0,nullptr);
        });
        VkMemoryPropertyFlags flags{};
        vmaGetAllocationMemoryProperties(c.allocator,result.allocation,&flags);
        if (!(flags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) throw std::runtime_error("Geometry allocation is not device-local");
    } catch (...) {
        graphics::destroyBuffer(staging); graphics::destroyBuffer(result); throw;
    }
    graphics::destroyBuffer(staging);
    return result;
}

Image createImage(uint32_t width,uint32_t height,VkFormat format,VkImageUsageFlags usage,VkImageAspectFlags aspect,bool comparison) {
    auto& c=graphics::internal::context;
    Image image{}; image.format=format;
    try {
        const VkImageCreateInfo ii{
            .sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,.format=format,
            .extent={width,height,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,
            .tiling=VK_IMAGE_TILING_OPTIMAL,.usage=usage,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,
        };
        const VmaAllocationCreateInfo allocation{.usage=VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,.requiredFlags=VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT};
        graphics::check(vmaCreateImage(c.allocator,&ii,&allocation,&image.handle,&image.allocation,nullptr),"create image");
        const VkImageViewCreateInfo vi{.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=image.handle,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange={aspect,0,1,0,1}};
        graphics::check(vkCreateImageView(c.device,&vi,nullptr,&image.view),"create image view");
        const auto address=comparison ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER : VK_SAMPLER_ADDRESS_MODE_REPEAT;
        const VkSamplerCreateInfo sampler{
            .sType=VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter=comparison ? VK_FILTER_NEAREST : VK_FILTER_LINEAR,
            .minFilter=comparison ? VK_FILTER_NEAREST : VK_FILTER_LINEAR,
            .mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU=address,.addressModeV=address,.addressModeW=address,
            .maxAnisotropy=1,.compareEnable=comparison ? VK_TRUE : VK_FALSE,
            .compareOp=VK_COMPARE_OP_LESS,.minLod=0,.maxLod=0,
            .borderColor=VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
        };
        graphics::check(vkCreateSampler(c.device,&sampler,nullptr,&image.sampler),"create sampler");
    } catch (...) { destroyImage(image); throw; }
    return image;
}

#if CG_LAB_LEVEL >= 3
Image loadTexture(const char* filename) {
    int width{},height{},channels{};
    std::unique_ptr<unsigned char,decltype(&stbi_image_free)> pixels(stbi_load(filename,&width,&height,&channels,STBI_rgb_alpha),stbi_image_free);
    if (!pixels) throw std::runtime_error(std::string("Cannot decode texture: ")+filename);
    const VkDeviceSize bytes=VkDeviceSize(width)*height*4;
    auto staging=graphics::createBuffer(bytes,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,pixels.get());
    Image image{};
    try {
        image=createImage(width,height,VK_FORMAT_R8G8B8A8_SRGB,VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,VK_IMAGE_ASPECT_COLOR_BIT,false);
        immediate([&](VkCommandBuffer command) {
            VkImageMemoryBarrier barrier{
                .sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
                .oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
                .image=image.handle,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1},
            };
            vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
            const VkBufferImageCopy region{.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={static_cast<uint32_t>(width),static_cast<uint32_t>(height),1}};
            vkCmdCopyBufferToImage(command,staging.handle,image.handle,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&region);
            barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
            barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        });
    } catch (...) { graphics::destroyBuffer(staging); destroyImage(image); throw; }
    graphics::destroyBuffer(staging);
    return image;
}
#endif

void destroyImage(Image& image) {
    auto& c=graphics::internal::context;
    if (image.sampler) vkDestroySampler(c.device,image.sampler,nullptr);
    if (image.view) vkDestroyImageView(c.device,image.view,nullptr);
    if (image.handle) vmaDestroyImage(c.allocator,image.handle,image.allocation);
    image={};
}
}
