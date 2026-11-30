#pragma once
#include "graphics_internal.hpp"
#include <string>

namespace graphics {
struct Buffer {
    VkBuffer handle{};
    VmaAllocation allocation{};
    void* mapped{};
    VkDeviceSize size{};
};
void check(VkResult result, const char* operation);
Buffer createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, const void* initialData=nullptr);
void destroyBuffer(Buffer& buffer);
VkShaderModule loadShader(const std::string& filename);
}
