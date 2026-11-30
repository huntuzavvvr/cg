#include "application.hpp"
#include "graphics.hpp"
#include "resources.hpp"
#include "icosahedron.hpp"
#include "scene.hpp"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace application {
namespace {
#if CG_LAB_LEVEL == 4
constexpr uint32_t shadowSize=1024;
#endif
constexpr uint32_t objectCount=CG_LAB_LEVEL==4 ? 2 : 1;
constexpr const char* title=CG_LAB_LEVEL==2 ? "Lab 2 | Camera and Lighting" : CG_LAB_LEVEL==3 ? "Lab 3 | Texture Mapping" : "Lab 4 | Shadow Mapping";
struct Draw { uint32_t firstIndex{},indexCount{}; };
struct Resources {
    graphics::Buffer vertices,indices,uniform;
    resources::Image texture,shadow;
    VkDescriptorSet descriptor{};
    VkDescriptorSetLayout setLayout{};
    VkDescriptorPool pool{};
    VkPipelineLayout pipelineLayout{};
    VkPipeline pipeline{},shadowPipeline{};
    VkShaderModule temporaryVertex{},temporaryFragment{};
    VkDeviceSize uniformStride{};
    bool shadowInitialized{};
    std::array<Draw,2> draws{{{0,60},{60,6}}};
} state;

math::Vec3 cameraPosition=CG_LAB_LEVEL==4 ? math::Vec3{3.8f,3,5.4f} : math::Vec3{2.8f,1.8f,4.5f};
float pitch=CG_LAB_LEVEL==4 ? -26 : -19, yaw=CG_LAB_LEVEL==4 ? -35 : -32, roll=0, fov=50;
math::Vec3 lightDirection=CG_LAB_LEVEL==4 ? math::Vec3{-0.8f,-1,0.2f} : math::Vec3{-0.6f,-1,-0.4f};
std::array<float,3> lightColor{1,0.96f,0.9f},ambientColor{0.75f,0.83f,1},specularColor{0.25f,0.25f,0.25f};
std::array<float,3> albedo=CG_LAB_LEVEL==2 ? std::array<float,3>{0.2f,0.55f,0.8f} : std::array<float,3>{1,1,1};
float lightIntensity=1,ambientIntensity=0.1f,shininess=32;
float shadowExtent=5,depthBiasConstant=1.5f,depthBiasSlope=1.5f;

math::Vec3 direction() {
    return math::length(lightDirection)>0.001f ? math::normalize(lightDirection) : math::Vec3{0,-1,0};
}

void createPipeline(bool shadow) {
    auto& c=graphics::internal::context;
    state.temporaryVertex=graphics::loadShader(shadow ? CG_SHADER_DIR "/shadow.vert.spv" : CG_SHADER_DIR "/scene.vert.spv");
    if (!shadow) state.temporaryFragment=graphics::loadShader(CG_SHADER_DIR "/scene.frag.spv");
    const VkPipelineShaderStageCreateInfo stages[]{
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=state.temporaryVertex,.pName="main"},
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=state.temporaryFragment,.pName="main"},
    };
    const VkVertexInputBindingDescription binding{0,sizeof(geometry::Vertex),VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attributes[]{
        {0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(geometry::Vertex,position)},
        {1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(geometry::Vertex,normal)},
        {2,0,VK_FORMAT_R32G32_SFLOAT,offsetof(geometry::Vertex,uv)},
    };
    const VkPipelineVertexInputStateCreateInfo vertex{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount=1,.pVertexBindingDescriptions=&binding,
        .vertexAttributeDescriptionCount=shadow ? 1u : CG_LAB_LEVEL>=3 ? 3u : 2u,.pVertexAttributeDescriptions=attributes,
    };
    const VkPipelineInputAssemblyStateCreateInfo assembly{.sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    const VkPipelineViewportStateCreateInfo viewport{.sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,.scissorCount=1};
    const VkPipelineRasterizationStateCreateInfo raster{
        .sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,.polygonMode=VK_POLYGON_MODE_FILL,
        .cullMode=VK_CULL_MODE_NONE,.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE,.depthBiasEnable=shadow ? VK_TRUE : VK_FALSE,.lineWidth=1,
    };
    const VkPipelineMultisampleStateCreateInfo samples{.sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
    const VkPipelineDepthStencilStateCreateInfo depth{.sType=VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,.depthTestEnable=VK_TRUE,.depthWriteEnable=VK_TRUE,.depthCompareOp=VK_COMPARE_OP_LESS};
    const VkPipelineColorBlendAttachmentState colorAttachment{.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT};
    const VkPipelineColorBlendStateCreateInfo blend{.sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=shadow ? 0u : 1u,.pAttachments=shadow ? nullptr : &colorAttachment};
    const VkDynamicState dynamicStates[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR,VK_DYNAMIC_STATE_DEPTH_BIAS};
    const VkPipelineDynamicStateCreateInfo dynamic{.sType=VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,.dynamicStateCount=shadow ? 3u : 2u,.pDynamicStates=dynamicStates};
    const VkPipelineRenderingCreateInfo rendering{.sType=VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,.depthAttachmentFormat=state.shadow.format};
    const VkGraphicsPipelineCreateInfo info{
        .sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,.pNext=shadow ? &rendering : nullptr,
        .stageCount=shadow ? 1u : 2u,.pStages=stages,.pVertexInputState=&vertex,.pInputAssemblyState=&assembly,
        .pViewportState=&viewport,.pRasterizationState=&raster,.pMultisampleState=&samples,.pDepthStencilState=&depth,
        .pColorBlendState=&blend,.pDynamicState=&dynamic,.layout=state.pipelineLayout,.renderPass=shadow ? VK_NULL_HANDLE : c.render_pass,
    };
    graphics::check(vkCreateGraphicsPipelines(c.device,VK_NULL_HANDLE,1,&info,nullptr,shadow ? &state.shadowPipeline : &state.pipeline),"create scene pipeline");
    vkDestroyShaderModule(c.device,state.temporaryVertex,nullptr);
    if (state.temporaryFragment) vkDestroyShaderModule(c.device,state.temporaryFragment,nullptr);
    state.temporaryVertex=state.temporaryFragment=VK_NULL_HANDLE;
}

void drawObjects(VkCommandBuffer command,VkPipeline pipeline) {
    vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
    const VkDeviceSize offset=0;
    vkCmdBindVertexBuffers(command,0,1,&state.vertices.handle,&offset);
    vkCmdBindIndexBuffer(command,state.indices.handle,0,VK_INDEX_TYPE_UINT32);
    for (uint32_t i=0;i<objectCount;++i) {
        const uint32_t dynamicOffset=static_cast<uint32_t>(i*state.uniformStride);
        vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_GRAPHICS,state.pipelineLayout,0,1,&state.descriptor,CG_LAB_LEVEL>=3 ? 1u : 0u,CG_LAB_LEVEL>=3 ? &dynamicOffset : nullptr);
        vkCmdDrawIndexed(command,state.draws[i].indexCount,1,state.draws[i].firstIndex,0,0);
    }
}

void updateUniforms(float aspect) {
    const float p=math::radians(pitch),y=math::radians(yaw),r=math::radians(roll);
    const math::Vec3 front{std::sin(y)*std::cos(p),std::sin(p),-std::cos(y)*std::cos(p)};
    const auto right=math::normalize(math::cross(front,{0,1,0}));
    const auto up=math::normalize(math::cross(right,front))*std::cos(r)+right*std::sin(r);
    const auto view=math::lookAt(cameraPosition,cameraPosition+front,up);
    const auto projection=math::perspective(math::radians(fov),aspect,0.1f,100);
    const auto sun=direction();
    const auto sunUp=std::abs(sun.y)>0.95f ? math::Vec3{0,0,1} : math::Vec3{0,1,0};
    const auto lightView=math::lookAt(sun*-10.0f,{0,0,0},sunUp);
    const auto lightVP=math::orthographic(shadowExtent,1,0.1f,30)*lightView;
    for (uint32_t i=0;i<objectCount;++i) {
        SceneUniform data{};
        data.viewProjection=projection*view;
        data.model=i==0 ? math::identity() : math::translation({0,-1.1f,0})*math::scaling({4,1,4});
        data.lightViewProjection=lightVP;
        data.cameraPosition={cameraPosition.x,cameraPosition.y,cameraPosition.z,1};
        data.lightDirection={sun.x,sun.y,sun.z,lightIntensity};
        data.lightColor={lightColor[0],lightColor[1],lightColor[2],1};
        data.ambient={ambientColor[0],ambientColor[1],ambientColor[2],ambientIntensity};
        const float floorTint=i==0 ? 1.0f : 0.7f;
        data.albedo={albedo[0]*floorTint,albedo[1]*floorTint,albedo[2]*floorTint,1};
        data.specular={specularColor[0],specularColor[1],specularColor[2],shininess};
        std::memcpy(static_cast<unsigned char*>(state.uniform.mapped)+i*state.uniformStride,&data,sizeof(data));
        graphics::check(vmaFlushAllocation(graphics::internal::context.allocator,state.uniform.allocation,i*state.uniformStride,sizeof(data)),"flush scene uniform");
    }
}

#if CG_LAB_LEVEL == 4
void recordShadow(VkCommandBuffer command) {
    VkImageMemoryBarrier barrier{
        .sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask=state.shadowInitialized ? VK_ACCESS_SHADER_READ_BIT : 0u,
        .dstAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        .oldLayout=state.shadowInitialized ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
        .image=state.shadow.handle,.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1},
    };
    vkCmdPipelineBarrier(command,state.shadowInitialized ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,0,0,nullptr,0,nullptr,1,&barrier);
    const VkRenderingAttachmentInfo attachment{
        .sType=VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,.imageView=state.shadow.view,
        .imageLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp=VK_ATTACHMENT_STORE_OP_STORE,.clearValue={.depthStencil={1,0}},
    };
    const VkRenderingInfo rendering{
        .sType=VK_STRUCTURE_TYPE_RENDERING_INFO,.renderArea={{0,0},{shadowSize,shadowSize}},
        .layerCount=1,.pDepthAttachment=&attachment,
    };
    vkCmdBeginRendering(command,&rendering);
    const VkViewport viewport{0,0,static_cast<float>(shadowSize),static_cast<float>(shadowSize),0,1};
    const VkRect2D scissor{{0,0},{shadowSize,shadowSize}};
    vkCmdSetViewport(command,0,1,&viewport); vkCmdSetScissor(command,0,1,&scissor);
    vkCmdSetDepthBias(command,depthBiasConstant,0,depthBiasSlope);
    drawObjects(command,state.shadowPipeline);
    vkCmdEndRendering(command);
    barrier.srcAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    barrier.newLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
    state.shadowInitialized=true;
}
#endif
}

bool initialize() {
    auto& c=graphics::internal::context;
    ImGui::StyleColorsDark();
    ImGui::GetStyle().FrameRounding=3;
    try {
        const auto mesh=geometry::makeIcosahedron();
        std::vector<geometry::Vertex> vertices(mesh.vertices.begin(),mesh.vertices.end());
        std::vector<uint32_t> indices(mesh.indices.begin(),mesh.indices.end());
#if CG_LAB_LEVEL == 4
        const std::array<geometry::Vertex,4> floor{{
            {{-1,0,-1},{0,1,0},{0,0}},{{1,0,-1},{0,1,0},{4,0}},
            {{1,0,1},{0,1,0},{4,4}},{{-1,0,1},{0,1,0},{0,4}},
        }};
        vertices.insert(vertices.end(),floor.begin(),floor.end());
        indices.insert(indices.end(),{60,62,61,60,63,62});
#endif
#if CG_LAB_LEVEL >= 3
        state.vertices=resources::deviceBuffer(vertices.size()*sizeof(geometry::Vertex),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices.data());
        state.indices=resources::deviceBuffer(indices.size()*sizeof(uint32_t),VK_BUFFER_USAGE_INDEX_BUFFER_BIT,indices.data());
        state.texture=resources::loadTexture(CG_ASSET_DIR "/checker.png");
#else
        state.vertices=graphics::createBuffer(vertices.size()*sizeof(geometry::Vertex),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices.data());
        state.indices=graphics::createBuffer(indices.size()*sizeof(uint32_t),VK_BUFFER_USAGE_INDEX_BUFFER_BIT,indices.data());
#endif
#if CG_LAB_LEVEL == 4
        VkFormat shadowFormat=VK_FORMAT_UNDEFINED;
        for (auto candidate:{VK_FORMAT_D32_SFLOAT,VK_FORMAT_D16_UNORM}) {
            VkFormatProperties properties{}; vkGetPhysicalDeviceFormatProperties(c.physical_device,candidate,&properties);
            const auto required=VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
            if ((properties.optimalTilingFeatures&required)==required) { shadowFormat=candidate; break; }
        }
        if (shadowFormat==VK_FORMAT_UNDEFINED) throw std::runtime_error("No sampled depth format");
        state.shadow=resources::createImage(shadowSize,shadowSize,shadowFormat,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,VK_IMAGE_ASPECT_DEPTH_BIT,true);
#endif
        VkPhysicalDeviceProperties properties{}; vkGetPhysicalDeviceProperties(c.physical_device,&properties);
        const VkDeviceSize alignment=CG_LAB_LEVEL>=3 ? std::max(VkDeviceSize(1),properties.limits.minUniformBufferOffsetAlignment) : 1;
        state.uniformStride=(sizeof(SceneUniform)+alignment-1)/alignment*alignment;
        state.uniform=graphics::createBuffer(state.uniformStride*objectCount,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        const VkDescriptorType uniformType=CG_LAB_LEVEL>=3 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        const VkDescriptorSetLayoutBinding bindings[]{
            {0,uniformType,1,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
            {1,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
            {2,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
        };
        const uint32_t imageCount=CG_LAB_LEVEL==4 ? 2 : CG_LAB_LEVEL==3 ? 1 : 0;
        const VkDescriptorSetLayoutCreateInfo layout{.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,.bindingCount=1+imageCount,.pBindings=bindings};
        graphics::check(vkCreateDescriptorSetLayout(c.device,&layout,nullptr,&state.setLayout),"create scene descriptor layout");
        const VkDescriptorPoolSize sizes[]{{uniformType,1},{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,imageCount}};
        const VkDescriptorPoolCreateInfo pool{.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,.maxSets=1,.poolSizeCount=imageCount ? 2u : 1u,.pPoolSizes=sizes};
        graphics::check(vkCreateDescriptorPool(c.device,&pool,nullptr,&state.pool),"create scene descriptor pool");
        const VkDescriptorSetAllocateInfo allocation{.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,.descriptorPool=state.pool,.descriptorSetCount=1,.pSetLayouts=&state.setLayout};
        graphics::check(vkAllocateDescriptorSets(c.device,&allocation,&state.descriptor),"allocate scene descriptor");
        const VkDescriptorBufferInfo buffer{state.uniform.handle,0,sizeof(SceneUniform)};
        const VkDescriptorImageInfo texture{state.texture.sampler,state.texture.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        const VkDescriptorImageInfo shadow{state.shadow.sampler,state.shadow.view,VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
        const VkWriteDescriptorSet writes[]{
            {.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=state.descriptor,.dstBinding=0,.descriptorCount=1,.descriptorType=uniformType,.pBufferInfo=&buffer},
            {.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=state.descriptor,.dstBinding=1,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,.pImageInfo=&texture},
            {.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=state.descriptor,.dstBinding=2,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,.pImageInfo=&shadow},
        };
        vkUpdateDescriptorSets(c.device,1+imageCount,writes,0,nullptr);
        const VkPipelineLayoutCreateInfo pipelineLayout{.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=1,.pSetLayouts=&state.setLayout};
        graphics::check(vkCreatePipelineLayout(c.device,&pipelineLayout,nullptr,&state.pipelineLayout),"create scene pipeline layout");
        createPipeline(false);
#if CG_LAB_LEVEL == 4
        createPipeline(true);
#endif
        std::cout<<"Lab "<<CG_LAB_LEVEL<<": scene ready, uniform stride "<<state.uniformStride<<", objects "<<objectCount<<'\n';
        return true;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n'; shutdown(); return false;
    }
}

void shutdown() {
    auto& c=graphics::internal::context;
    vkQueueWaitIdle(c.graphics_queue);
    if (state.pipeline) vkDestroyPipeline(c.device,state.pipeline,nullptr);
    if (state.shadowPipeline) vkDestroyPipeline(c.device,state.shadowPipeline,nullptr);
    if (state.temporaryVertex) vkDestroyShaderModule(c.device,state.temporaryVertex,nullptr);
    if (state.temporaryFragment) vkDestroyShaderModule(c.device,state.temporaryFragment,nullptr);
    if (state.pipelineLayout) vkDestroyPipelineLayout(c.device,state.pipelineLayout,nullptr);
    if (state.pool) vkDestroyDescriptorPool(c.device,state.pool,nullptr);
    if (state.setLayout) vkDestroyDescriptorSetLayout(c.device,state.setLayout,nullptr);
    resources::destroyImage(state.shadow); resources::destroyImage(state.texture);
    graphics::destroyBuffer(state.uniform); graphics::destroyBuffer(state.indices); graphics::destroyBuffer(state.vertices);
    state={};
}

void update() {
    ImGui::SetNextWindowPos({16,16},ImGuiCond_Always);
    ImGui::SetNextWindowSize({350,std::max(420.0f,ImGui::GetIO().DisplaySize.y-32)},ImGuiCond_Always);
    ImGui::Begin(title,nullptr,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
    ImGui::PushItemWidth(180);
    ImGui::Text("Variant 11 | Regular icosahedron");
    ImGui::TextDisabled(CG_LAB_LEVEL==4 ? "Icosahedron and floor" : "12 vertices / 30 edges / 20 faces");
    ImGui::Separator(); ImGui::Text("CAMERA");
    ImGui::DragFloat3("Position",&cameraPosition.x,0.03f,-20,20,"%.2f");
    ImGui::SliderFloat("Pitch",&pitch,-89,89,"%.1f",ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderFloat("Yaw",&yaw,-180,180,"%.1f");
    ImGui::SliderFloat("Roll",&roll,-180,180,"%.1f");
    ImGui::SliderFloat("Field of view",&fov,20,90,"%.0f",ImGuiSliderFlags_AlwaysClamp);
    ImGui::Separator(); ImGui::Text("DIRECTIONAL LIGHT");
    ImGui::DragFloat3("Direction",&lightDirection.x,0.01f,-1,1,"%.2f");
    ImGui::ColorEdit3("Light color",lightColor.data());
    ImGui::SliderFloat("Light intensity",&lightIntensity,0,5,"%.2f");
    ImGui::Separator(); ImGui::Text("AMBIENT LIGHT");
    ImGui::ColorEdit3("Ambient color",ambientColor.data());
    ImGui::SliderFloat("Ambient intensity",&ambientIntensity,0,1,"%.2f");
    ImGui::Separator(); ImGui::Text("MATERIAL");
    ImGui::ColorEdit3("Albedo",albedo.data());
    ImGui::ColorEdit3("Specular color",specularColor.data());
    ImGui::SliderFloat("Shininess",&shininess,1,256,"%.0f",ImGuiSliderFlags_AlwaysClamp);
#if CG_LAB_LEVEL >= 3
    ImGui::TextDisabled("Albedo texture: checker.png");
#endif
#if CG_LAB_LEVEL == 4
    ImGui::Separator(); ImGui::Text("SHADOW MAP");
    ImGui::SliderFloat("Sun half extent",&shadowExtent,2,12,"%.2f",ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderFloat("Depth bias constant",&depthBiasConstant,0,5,"%.2f");
    ImGui::SliderFloat("Depth bias slope",&depthBiasSlope,0,5,"%.2f");
#endif
    ImGui::PopItemWidth(); ImGui::End();
}

void render(const graphics::internal::FrameData& frame) {
    auto& c=graphics::internal::context;
    const uint32_t left=std::min(static_cast<uint32_t>(382*c.swapchain_extent.width/std::max(1.0f,ImGui::GetIO().DisplaySize.x)),c.swapchain_extent.width-1);
    const uint32_t width=c.swapchain_extent.width-left,height=c.swapchain_extent.height;
    updateUniforms(static_cast<float>(width)/height);
    graphics::check(vkResetCommandBuffer(frame.command_buffer,0),"reset scene command");
    const VkCommandBufferBeginInfo begin{.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    graphics::check(vkBeginCommandBuffer(frame.command_buffer,&begin),"begin scene command");
#if CG_LAB_LEVEL == 4
    recordShadow(frame.command_buffer);
#endif
    const VkClearValue clears[]{{.color={{0.045f,0.055f,0.075f,1}}},{.depthStencil={1,0}}};
    const VkRenderPassBeginInfo pass{
        .sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=c.render_pass,.framebuffer=frame.framebuffer,
        .renderArea={.extent=c.swapchain_extent},.clearValueCount=2,.pClearValues=clears,
    };
    vkCmdBeginRenderPass(frame.command_buffer,&pass,VK_SUBPASS_CONTENTS_INLINE);
    const VkViewport viewport{static_cast<float>(left),0,static_cast<float>(width),static_cast<float>(height),0,1};
    const VkRect2D scissor{{static_cast<int32_t>(left),0},{width,height}};
    vkCmdSetViewport(frame.command_buffer,0,1,&viewport); vkCmdSetScissor(frame.command_buffer,0,1,&scissor);
    drawObjects(frame.command_buffer,state.pipeline);
    vkCmdEndRenderPass(frame.command_buffer);
    graphics::check(vkEndCommandBuffer(frame.command_buffer),"end scene command");
}

void testControls() {
    cameraPosition={-2.7f,1.7f,4.3f}; pitch=-18.5f; yaw=32.1f; roll=-5; fov=60;
    lightDirection={0.7f,-1,-0.6f}; lightColor={1,0.72f,0.45f}; lightIntensity=1.15f;
    ambientColor={0.65f,0.78f,1}; ambientIntensity=0.12f;
    albedo=CG_LAB_LEVEL==2 ? std::array<float,3>{0.55f,0.72f,0.9f} : std::array<float,3>{0.9f,1,0.9f};
    shininess=64; shadowExtent=4; depthBiasConstant=1.2f; depthBiasSlope=1.5f;
}
}
