#include "graphics.hpp"
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace graphics {
void check(VkResult result, const char* operation) {
    if (result!=VK_SUCCESS) throw std::runtime_error(std::string(operation)+": VkResult="+std::to_string(result));
}
Buffer createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, const void* initialData) {
    Buffer buffer{}; buffer.size=size;
    const VkBufferCreateInfo info{.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=size,.usage=usage,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    const VmaAllocationCreateInfo allocation{
        .flags=VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT|VMA_ALLOCATION_CREATE_MAPPED_BIT,.usage=VMA_MEMORY_USAGE_AUTO,
    };
    VmaAllocationInfo mapped{};
    check(vmaCreateBuffer(internal::context.allocator,&info,&allocation,&buffer.handle,&buffer.allocation,&mapped),"vmaCreateBuffer");
    buffer.mapped=mapped.pMappedData;
    if (initialData) {
        std::memcpy(buffer.mapped,initialData,static_cast<size_t>(size));
        vmaFlushAllocation(internal::context.allocator,buffer.allocation,0,size);
    }
    return buffer;
}
void destroyBuffer(Buffer& buffer) {
    if (buffer.handle) vmaDestroyBuffer(internal::context.allocator,buffer.handle,buffer.allocation);
    buffer={};
}
VkShaderModule loadShader(const std::string& filename) {
    std::ifstream file(filename,std::ios::binary|std::ios::ate);
    if (!file) throw std::runtime_error("Cannot open shader: "+filename);
    const auto size=file.tellg();
    if (size<=0 || size%4!=0) throw std::runtime_error("Invalid SPIR-V size: "+filename);
    std::vector<uint32_t> code(static_cast<size_t>(size)/4);
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(code.data()),size)) throw std::runtime_error("Cannot read shader: "+filename);
    const VkShaderModuleCreateInfo info{.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=static_cast<size_t>(size),.pCode=code.data()};
    VkShaderModule module{};
    check(vkCreateShaderModule(internal::context.device,&info,nullptr,&module),"vkCreateShaderModule");
    return module;
}
}
