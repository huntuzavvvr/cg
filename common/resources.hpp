#pragma once
#include "graphics.hpp"
#include <functional>

namespace resources {
struct Image {
    VkImage handle{};
    VmaAllocation allocation{};
    VkImageView view{};
    VkSampler sampler{};
    VkFormat format{};
};
void immediate(const std::function<void(VkCommandBuffer)>& commands);
graphics::Buffer deviceBuffer(VkDeviceSize size,VkBufferUsageFlags usage,const void* data);
Image createImage(uint32_t width,uint32_t height,VkFormat format,VkImageUsageFlags usage,VkImageAspectFlags aspect,bool comparison);
Image loadTexture(const char* filename);
void destroyImage(Image& image);
}
