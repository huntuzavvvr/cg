#include "application.hpp"
#include "graphics.hpp"
#include "icosahedron.hpp"

#include <imgui.h>
#include <cstddef>
#include <cstring>
#include <iostream>

namespace application {
namespace {

struct Resources {
    graphics::Buffer vertices;
    graphics::Buffer indices;
    graphics::Buffer uniform;
    VkDescriptorSet descriptorSet{};
    VkDescriptorSetLayout setLayout{};
    VkDescriptorPool pool{};
    VkPipelineLayout pipelineLayout{};
    VkPipeline pipeline{};
    VkShaderModule vertexShader{};
    VkShaderModule fragmentShader{};
} resources;

void createPipeline() {
    auto& context = graphics::internal::context;
    resources.vertexShader = graphics::loadShader(CG_SHADER_DIR "/icosahedron.vert.spv");
    resources.fragmentShader = graphics::loadShader(CG_SHADER_DIR "/icosahedron.frag.spv");
    const VkPipelineShaderStageCreateInfo stages[]{
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=resources.vertexShader,.pName="main"},
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=resources.fragmentShader,.pName="main"},
    };
    const VkVertexInputBindingDescription binding{0,sizeof(geometry::Vertex),VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attributes[]{
        {0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(geometry::Vertex,position)},
        {1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(geometry::Vertex,normal)},
    };
    const VkPipelineVertexInputStateCreateInfo vertexInput{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount=1,.pVertexBindingDescriptions=&binding,
        .vertexAttributeDescriptionCount=2,.pVertexAttributeDescriptions=attributes,
    };
    const VkPipelineInputAssemblyStateCreateInfo assembly{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    };
    const VkPipelineViewportStateCreateInfo viewport{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,.scissorCount=1,
    };
    const VkPipelineRasterizationStateCreateInfo rasterization{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode=VK_POLYGON_MODE_FILL,.cullMode=VK_CULL_MODE_NONE,
        .frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE,.lineWidth=1,
    };
    const VkPipelineMultisampleStateCreateInfo multisample{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT,
    };
    const VkPipelineDepthStencilStateCreateInfo depth{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable=VK_TRUE,.depthWriteEnable=VK_TRUE,.depthCompareOp=VK_COMPARE_OP_LESS,
    };
    const VkPipelineColorBlendAttachmentState blendAttachment{
        .colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT,
    };
    const VkPipelineColorBlendStateCreateInfo blend{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount=1,.pAttachments=&blendAttachment,
    };
    const VkDynamicState dynamicStates[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};
    const VkPipelineDynamicStateCreateInfo dynamic{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,.dynamicStateCount=2,.pDynamicStates=dynamicStates,
    };
    const VkGraphicsPipelineCreateInfo pipeline{
        .sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount=2,.pStages=stages,.pVertexInputState=&vertexInput,
        .pInputAssemblyState=&assembly,.pViewportState=&viewport,
        .pRasterizationState=&rasterization,.pMultisampleState=&multisample,
        .pDepthStencilState=&depth,.pColorBlendState=&blend,.pDynamicState=&dynamic,
        .layout=resources.pipelineLayout,.renderPass=context.render_pass,.subpass=0,
    };
    graphics::check(vkCreateGraphicsPipelines(context.device,VK_NULL_HANDLE,1,&pipeline,nullptr,&resources.pipeline),"vkCreateGraphicsPipelines");
    vkDestroyShaderModule(context.device,resources.vertexShader,nullptr);
    vkDestroyShaderModule(context.device,resources.fragmentShader,nullptr);
    resources.vertexShader = resources.fragmentShader = VK_NULL_HANDLE;
}

} // namespace

bool initialize() {
    auto& context = graphics::internal::context;
    ImGui::StyleColorsDark();
    try {
        const auto mesh = geometry::makeIcosahedron();
        resources.vertices = graphics::createBuffer(sizeof(mesh.vertices),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,mesh.vertices.data());
        resources.indices = graphics::createBuffer(sizeof(mesh.indices),VK_BUFFER_USAGE_INDEX_BUFFER_BIT,mesh.indices.data());
        const VkDescriptorSetLayoutBinding binding{
            .binding=0,.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,.descriptorCount=1,.stageFlags=VK_SHADER_STAGE_VERTEX_BIT,
        };
        const VkDescriptorSetLayoutCreateInfo setLayout{
            .sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,.bindingCount=1,.pBindings=&binding,
        };
        graphics::check(vkCreateDescriptorSetLayout(context.device,&setLayout,nullptr,&resources.setLayout),"vkCreateDescriptorSetLayout");
        const VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1};
        const VkDescriptorPoolCreateInfo pool{
            .sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .maxSets=1,.poolSizeCount=1,.pPoolSizes=&poolSize,
        };
        graphics::check(vkCreateDescriptorPool(context.device,&pool,nullptr,&resources.pool),"vkCreateDescriptorPool");
        const VkDescriptorSetAllocateInfo allocate{
            .sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,.descriptorPool=resources.pool,
            .descriptorSetCount=1,.pSetLayouts=&resources.setLayout,
        };
        graphics::check(vkAllocateDescriptorSets(context.device,&allocate,&resources.descriptorSet),"vkAllocateDescriptorSets");
        resources.uniform = graphics::createBuffer(sizeof(math::Mat4),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        const VkDescriptorBufferInfo buffer{resources.uniform.handle,0,sizeof(math::Mat4)};
        const VkWriteDescriptorSet write{
            .sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=resources.descriptorSet,
            .dstBinding=0,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,.pBufferInfo=&buffer,
        };
        vkUpdateDescriptorSets(context.device,1,&write,0,nullptr);
        const VkPipelineLayoutCreateInfo layout{
            .sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=1,.pSetLayouts=&resources.setLayout,
        };
        graphics::check(vkCreatePipelineLayout(context.device,&layout,nullptr,&resources.pipelineLayout),"vkCreatePipelineLayout");
        createPipeline();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Application initialization failed: " << e.what() << '\n';
        shutdown();
        return false;
    }
}

void shutdown() {
    auto& context = graphics::internal::context;
    vkQueueWaitIdle(context.graphics_queue);
    if (resources.pipeline) vkDestroyPipeline(context.device,resources.pipeline,nullptr);
    if (resources.vertexShader) vkDestroyShaderModule(context.device,resources.vertexShader,nullptr);
    if (resources.fragmentShader) vkDestroyShaderModule(context.device,resources.fragmentShader,nullptr);
    if (resources.pipelineLayout) vkDestroyPipelineLayout(context.device,resources.pipelineLayout,nullptr);
    if (resources.pool) vkDestroyDescriptorPool(context.device,resources.pool,nullptr);
    if (resources.setLayout) vkDestroyDescriptorSetLayout(context.device,resources.setLayout,nullptr);
    graphics::destroyBuffer(resources.uniform);
    graphics::destroyBuffer(resources.indices);
    graphics::destroyBuffer(resources.vertices);
    resources = {};
}

void update() {
    ImGui::SetNextWindowPos({16,16},ImGuiCond_Always);
    ImGui::SetNextWindowSize({240,124},ImGuiCond_Always);
    ImGui::Begin("CG Lab 1 | Variant 11",nullptr,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
    ImGui::Text("Regular icosahedron");
    ImGui::Separator();
    ImGui::Text("Vertices: 12");
    ImGui::Text("Edges:    30");
    ImGui::Text("Faces:    20");
    ImGui::End();
}

void render(const graphics::internal::FrameData& fd) {
    const auto& context = graphics::internal::context;
    if (!fd.command_buffer) return;
    graphics::check(vkResetCommandBuffer(fd.command_buffer,0),"vkResetCommandBuffer");
    const VkCommandBufferBeginInfo begin{
        .sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    graphics::check(vkBeginCommandBuffer(fd.command_buffer,&begin),"vkBeginCommandBuffer");
    const VkClearValue clearValues[]{ {.color={{0.065f,0.08f,0.11f,1}}}, {.depthStencil={1,0}} };
    const VkRenderPassBeginInfo pass{
        .sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=context.render_pass,.framebuffer=fd.framebuffer,
        .renderArea={.extent=context.swapchain_extent},.clearValueCount=2,.pClearValues=clearValues,
    };
    vkCmdBeginRenderPass(fd.command_buffer,&pass,VK_SUBPASS_CONTENTS_INLINE);
    const uint32_t width = context.swapchain_extent.width;
    const uint32_t height = context.swapchain_extent.height;
    const VkViewport viewport{0,0,static_cast<float>(width),static_cast<float>(height),0,1};
    const VkRect2D scissor{{0,0},{width,height}};
    vkCmdSetViewport(fd.command_buffer,0,1,&viewport);
    vkCmdSetScissor(fd.command_buffer,0,1,&scissor);
    vkCmdBindPipeline(fd.command_buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,resources.pipeline);
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(fd.command_buffer,0,1,&resources.vertices.handle,&offset);
    vkCmdBindIndexBuffer(fd.command_buffer,resources.indices.handle,0,VK_INDEX_TYPE_UINT32);
    const float aspect = static_cast<float>(width)/height;
    const auto view = math::lookAt({2.2f,1.6f,3.8f},{0,0,0},{0,1,0});
    const auto projection = math::perspective(math::radians(50),aspect,0.1f,100);
    const auto viewProjection = projection*view;
    // The model is fixed at the origin. prepare() waited for the previous GPU frame.
    std::memcpy(resources.uniform.mapped,&viewProjection,sizeof(viewProjection));
    vmaFlushAllocation(context.allocator,resources.uniform.allocation,0,sizeof(viewProjection));
    vkCmdBindDescriptorSets(fd.command_buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,resources.pipelineLayout,0,1,&resources.descriptorSet,0,nullptr);
    vkCmdDrawIndexed(fd.command_buffer,60,1,0,0,0);
    vkCmdEndRenderPass(fd.command_buffer);
    graphics::check(vkEndCommandBuffer(fd.command_buffer),"vkEndCommandBuffer");
}

} // namespace application
