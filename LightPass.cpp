#include "LightPass.hpp"
#include "vkShader.hpp"
namespace doro {
	LightPass::~LightPass() {
		clean();
	};

	void LightPass::init(VkDevice dev, VkPhysicalDevice phyDevice, VkExtent2D ext,
		VkImageView positionView, VkImageView normalView, VkImageView albedoView, VkImageView materialView) {
		device = dev;
		physicalDevice = phyDevice;
		extent = ext;

		createLightImage();
		createLightSampler();
		createRenderPass();
		createFramebuffers();
		createLightUBObuffer();
		createDescriptorSetLayout();
		createPipelineLayout();
		createDescriptor(positionView, normalView, albedoView, materialView);
		createPipeline();
	};

	void LightPass::resize(VkExtent2D newExtent) {
		hdrImage.reset();
		extent = newExtent;

		createLightImage();
		createFramebuffers();
	};

	void LightPass::record(VkCommandBuffer cmd) const {
		VkClearValue clearVale{};
		clearVale.color = { 0.0f, 0.0f, 0.0f, 0.0f };
		clearVale.depthStencil = { 1.0f, 0 };

		VkRenderPassBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		beginInfo.renderPass = LightRenderPass;
		beginInfo.framebuffer = framebuffer;   // 离屏，非交换链
		beginInfo.renderArea = { {0, 0}, extent };
		beginInfo.clearValueCount = 1;
		beginInfo.pClearValues = &clearVale;

		VkViewport viewport{};
		viewport.x = 0.0f; viewport.y = 0.0f;
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0f; viewport.maxDepth = 1.0f;

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = extent;

		vkCmdBeginRenderPass(cmd, &beginInfo, VK_SUBPASS_CONTENTS_INLINE);
		vkCmdSetViewport(cmd, 0, 1, &viewport);
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout,0, 1, &descriptorSet, 0, nullptr);
		vkCmdDraw(cmd, 4, 1, 0, 0);

		vkCmdEndRenderPass(cmd);
	};

	void LightPass::clean() {
		if (pipeline != VK_NULL_HANDLE) {
			vkDestroyPipeline(device, pipeline, nullptr);
			pipeline = VK_NULL_HANDLE;
		}
		if (pipelineLayout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
			pipelineLayout = VK_NULL_HANDLE;
		}
		if (descriptorSetLayout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
			descriptorSetLayout = VK_NULL_HANDLE;
		}
		if (descriptorPool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(device, descriptorPool, nullptr);
			descriptorPool = VK_NULL_HANDLE;
		}
		if (LightRenderPass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, LightRenderPass, nullptr);
			LightRenderPass = VK_NULL_HANDLE;
		}
		if (framebuffer != VK_NULL_HANDLE) {
			vkDestroyFramebuffer(device, framebuffer, nullptr);
			framebuffer = VK_NULL_HANDLE;
		}
		hdrImage.reset();
		sampler.reset();
		lightUboBuffer.reset();
	};
	void LightPass::updateLightUBO(glm::vec4 direction, glm::vec4 color, glm::vec4 cameraPos) {
		glm::vec4 lightData[3] = { direction, color, cameraPos };
		void* data = lightUboBuffer->map(0, sizeof(glm::vec4) * 3);
		memcpy(data, lightData, sizeof(lightData));
		lightUboBuffer->unmap();
	};
	void LightPass::createLightImage() {
		ImageCreateInfo lightImageInfo{};
		lightImageInfo.width = extent.width;
		lightImageInfo.height = extent.height;
		lightImageInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
		lightImageInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
		lightImageInfo.mipLevels = 1;
		lightImageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		lightImageInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		lightImageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

		hdrImage = std::make_unique<vkImage>(lightImageInfo, physicalDevice, device);
	};
	void LightPass::createLightSampler() {
		SamplerCreateInfo samplerInfo{};
		samplerInfo.minFilter = VK_FILTER_NEAREST;
		samplerInfo.magFilter = VK_FILTER_NEAREST;
		samplerInfo.mipLevels = 1;
		samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.maxAnisotropy = 1.0f;
		samplerInfo.compareOp = VK_COMPARE_OP_NEVER;

		sampler = std::make_unique<vkSampler>(samplerInfo, device);
	};
	void LightPass::createRenderPass() {
		VkAttachmentDescription attachment{};
		attachment.format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachment.samples = VK_SAMPLE_COUNT_1_BIT;
		attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkAttachmentReference attachmentRef{};
		attachmentRef.attachment = 0;
		attachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &attachmentRef;
		subpass.pDepthStencilAttachment = nullptr;

		VkRenderPassCreateInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = 1;
		renderPassInfo.pAttachments = &attachment;
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpass;

		VkResult res = vkCreateRenderPass(device, &renderPassInfo, nullptr, &LightRenderPass);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建光照渲染通道失败");
		}
	};

	void LightPass::createFramebuffers() {
		VkImageView attachmentFrameBuffer = hdrImage->getView();

		VkFramebufferCreateInfo framebufferInfo{};
		framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebufferInfo.attachmentCount = 1;
		framebufferInfo.pAttachments = &attachmentFrameBuffer;
		framebufferInfo.renderPass = LightRenderPass;
		framebufferInfo.width = extent.width;
		framebufferInfo.height = extent.height;
		framebufferInfo.layers = 1;
		
		VkResult res = vkCreateFramebuffer(device, &framebufferInfo, nullptr, &framebuffer);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建光照帧缓冲区失败");
		}
	};
	void LightPass::createLightUBObuffer() {
		BufferCreateInfo uboInfo{};
		uboInfo.size = sizeof(glm::vec4) * 3;
		uboInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		// 使用 HOST_VISIBLE 且 COHERENT，方便每帧直接映射更新
		uboInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

		lightUboBuffer = std::make_unique<vkBuffer>(uboInfo, physicalDevice, device);
	};
	void LightPass::createDescriptorSetLayout() {
		std::array<VkDescriptorSetLayoutBinding, 5> bindings{};
		for (uint32_t i = 0; i < 4; ++i) {
			bindings[i].binding = i;
			bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			bindings[i].descriptorCount = 1;
			bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		}
		bindings[4].binding = 4;
		bindings[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		bindings[4].descriptorCount = 1;
		bindings[4].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo LayoutInfo{};
		LayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		LayoutInfo.bindingCount = 5;
		LayoutInfo.pBindings = bindings.data();
		
		VkResult res = vkCreateDescriptorSetLayout(device, &LayoutInfo, nullptr, &descriptorSetLayout);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建光照ubo布局失败");
		}
	};
	void LightPass::createPipelineLayout() {
		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 1;
		pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout;
		VkResult res = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout);
		if (res != VK_SUCCESS) { throw std::runtime_error("创建GBuffer管线布局失败"); }
	};
	void LightPass::createDescriptor(VkImageView positionView, VkImageView normalView, VkImageView albedoView, VkImageView materialView) {
		std::array<VkDescriptorPoolSize, 2> poolSizes{};
		poolSizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		poolSizes[0].descriptorCount = 4;   // 4 张纹理
		poolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSizes[1].descriptorCount = 1;   // 1 个 UBO

		VkDescriptorPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
		poolInfo.pPoolSizes = poolSizes.data();
		poolInfo.maxSets = 1;
		VkResult res0 = vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool);
		if (res0 != VK_SUCCESS) {
			throw std::runtime_error("创建光照描述符集池失败");
		}

		VkDescriptorSetAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		allocInfo.descriptorPool = descriptorPool;
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &descriptorSetLayout;
		VkResult res1 = vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet);
		if (res1 != VK_SUCCESS) {
			throw std::runtime_error("创建光照描述符集失败");
		}

		VkDescriptorBufferInfo bufferInfo{};
		bufferInfo.buffer = lightUboBuffer->getBuffer();
		bufferInfo.offset = 0;
		bufferInfo.range = sizeof(glm::vec4) * 3;

		VkDescriptorImageInfo imageInfos[4]{};
		imageInfos[0].imageView = positionView; // 从GBufferPass获取
		imageInfos[1].imageView = normalView;
		imageInfos[2].imageView = albedoView;
		imageInfos[3].imageView = materialView;
		for (int i = 0; i < 4; ++i) {
			imageInfos[i].sampler = sampler->getSampler(); // 4张图用同一个采样器
			imageInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		}

		std::array<VkWriteDescriptorSet, 5> writes{};

		for (uint32_t i = 0; i < 4; ++i) {
			writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[i].dstSet = descriptorSet;                
			writes[i].dstBinding = i;                      
			writes[i].descriptorCount = 1;                   
			writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; 
			writes[i].pImageInfo = &imageInfos[i];           
		}
		writes[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		writes[4].dstSet = descriptorSet;                    
		writes[4].dstBinding = 4;                          
		writes[4].descriptorCount = 1;
		writes[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; 
		writes[4].pBufferInfo = &bufferInfo;                

		vkUpdateDescriptorSets(device, 5, writes.data(), 0, nullptr);
	};

	void LightPass::createPipeline() {
		vkShader vert = vkShader::fromFile("spv/light/lightVert.vs.spv", device);
		vkShader frag = vkShader::fromFile("spv/light/lightFrag.frag.spv", device);

		VkPipelineShaderStageCreateInfo vertStage{};
		vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertStage.module = vert.getModule();
		vertStage.pName = "main";
		VkPipelineShaderStageCreateInfo fragStage{};
		fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragStage.module = frag.getModule();
		fragStage.pName = "main";

		VkPipelineShaderStageCreateInfo shaderStages[] = { vertStage,fragStage };

		VkPipelineVertexInputStateCreateInfo vertexInput{};
		vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInput.vertexBindingDescriptionCount = 0;
		vertexInput.vertexAttributeDescriptionCount = 0;

		VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
		inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
		inputAssembly.primitiveRestartEnable = VK_FALSE;

		VkPipelineViewportStateCreateInfo viewportState{};
		viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportState.viewportCount = 1;
		viewportState.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo rasterizer{};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;
		rasterizer.rasterizerDiscardEnable = VK_FALSE;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;        // 剔除背面
		rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; 
		rasterizer.lineWidth = 1.0f;

		VkPipelineMultisampleStateCreateInfo multisampling{};
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.sampleShadingEnable = VK_FALSE;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		VkPipelineDepthStencilStateCreateInfo depthStencil{};
		depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthStencil.depthTestEnable = VK_FALSE;
		depthStencil.depthWriteEnable = VK_FALSE;
		depthStencil.depthCompareOp = VK_COMPARE_OP_NEVER;  
		depthStencil.stencilTestEnable = VK_FALSE;

		VkPipelineColorBlendAttachmentState colorBlendAttachment{};
		colorBlendAttachment.blendEnable = VK_FALSE;
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT;

		VkPipelineColorBlendStateCreateInfo colorBlending{};
		colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlending.logicOpEnable = VK_FALSE;
		colorBlending.attachmentCount = 1;
		colorBlending.pAttachments = &colorBlendAttachment;

		VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamicState{};
		dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicState.dynamicStateCount = 2;
		dynamicState.pDynamicStates = dynamicStates;

		VkGraphicsPipelineCreateInfo pipelineInfo{};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipelineInfo.stageCount = 2;
		pipelineInfo.pStages = shaderStages;
		pipelineInfo.pVertexInputState = &vertexInput;
		pipelineInfo.pInputAssemblyState = &inputAssembly;
		pipelineInfo.pViewportState = &viewportState;
		pipelineInfo.pRasterizationState = &rasterizer;
		pipelineInfo.pMultisampleState = &multisampling;
		pipelineInfo.pDepthStencilState = &depthStencil;
		pipelineInfo.pColorBlendState = &colorBlending;
		pipelineInfo.pDynamicState = &dynamicState;
		pipelineInfo.layout = pipelineLayout;
		pipelineInfo.renderPass = LightRenderPass;
		pipelineInfo.subpass = 0;

		VkResult res = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建光照管线失败");
		}
	};
}
