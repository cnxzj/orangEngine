#include "GBufferPass.hpp"
#include "myStruct.hpp"
#include "vkShader.hpp"
namespace doro {
	GBufferPass::~GBufferPass() {
		clean();
	};
	void GBufferPass::init(VkDevice dev, VkPhysicalDevice phyDevice, VkFormat depthImageFormat, VkExtent2D ext,
		const std::vector<VkImageView>& depthImageViews, int max_frame_in_flight) {
		device = dev;
		physicalDevice = phyDevice;
		extent = ext;
		MAX_FRAMES_IN_FLIGHT = max_frame_in_flight;

		createGBufferImages();
		createRenderPass(depthImageFormat);
		initViewProjBuffer();
		createFramebuffers(depthImageViews);

		createDescriptorSetLayout();
		createDescriptorPool();
		createDescriptor();
		updateDescriptorSets();

		createPipelineLayout();
		createPipeline();
	};
	void GBufferPass::resize(VkExtent2D newExtent, const std::vector<VkImageView>& depthImageViews, int NEW_MAX_FRAMES_IN_FLIGHT) {
		
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vkDestroyFramebuffer(device, framebuffers[i], nullptr);

			GBufferPositionImage[i].reset();
			GBufferNormalImage[i].reset();
			GBufferAlbedoImage[i].reset();
			GBufferMaterialImage[i].reset();
		}
		framebuffers.clear();

		GBufferPositionImage.clear();
		GBufferNormalImage.clear();
		GBufferAlbedoImage.clear();
		GBufferMaterialImage.clear();

		extent = newExtent;
		MAX_FRAMES_IN_FLIGHT = NEW_MAX_FRAMES_IN_FLIGHT;

		createGBufferImages();
		createFramebuffers(depthImageViews);
		updateDescriptorSets();
	};
	void GBufferPass::record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& meshes, const glm::mat4& V, const glm::mat4& P) const {
		VkRenderPassBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		beginInfo.renderPass = GBufferRenderPass;
		beginInfo.framebuffer = framebuffers[imageIndex];   // 离屏，非交换链
		beginInfo.renderArea = { {0, 0}, extent };

		std::array<VkClearValue, 5> clearValues{};
		clearValues[0].color = { {0.0f, 0.0f, 0.0f, 0.0f} };   // position
		clearValues[1].color = { {0.0f, 0.0f, 0.0f, 0.0f} };   // normal
		clearValues[2].color = { {0.0f, 0.0f, 0.0f, 0.0f} };   // albedo
		clearValues[3].color = { {0.0f, 0.0f, 0.0f, 0.0f} };   // material
		clearValues[4].depthStencil = { 1.0f, 0 };             // depth (不清除)
		beginInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
		beginInfo.pClearValues = clearValues.data();

		vkCmdBeginRenderPass(cmd, &beginInfo, VK_SUBPASS_CONTENTS_INLINE);

		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

		VkViewport viewport{};
		viewport.x = 0.0f; viewport.y = 0.0f;
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0f; viewport.maxDepth = 1.0f;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		// 绑定描述符集（包含相机矩阵）
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout,
			0, 1, &descriptorSet[imageIndex], 0, nullptr);

		// 遍历所有网格绘制
		for (const auto& mesh : meshes) {
			VkBuffer vb = mesh.vertexBuffer->getBuffer();
			VkDeviceSize offset = 0;
			vkCmdBindVertexBuffers(cmd, 0, 1, &vb, &offset);
			vkCmdBindIndexBuffer(cmd, mesh.indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);
			vkCmdDrawIndexed(cmd, mesh.indexCount, 1, 0, 0, 0);
		}

		vkCmdEndRenderPass(cmd);
	};
	void GBufferPass::clean() {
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
		if (GBufferRenderPass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, GBufferRenderPass, nullptr);
			GBufferRenderPass = VK_NULL_HANDLE;
		}

		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vkDestroyFramebuffer(device, framebuffers[i], nullptr);

			GBufferPositionImage[i].reset();
			GBufferNormalImage[i].reset();
			GBufferAlbedoImage[i].reset();
			GBufferMaterialImage[i].reset();

			viewProjBuffer[i].reset();
		}

		framebuffers.clear();

		GBufferPositionImage.clear();
		GBufferNormalImage.clear();
		GBufferAlbedoImage.clear();
		GBufferMaterialImage.clear();

		viewProjBuffer.clear();
	}
	void GBufferPass::updateCamera(uint32_t imageIndex, const glm::mat4& view,const glm::mat4& proj) {
		glm::mat4 matrices[2] = { view, proj };
		void* data = viewProjBuffer[imageIndex]->map(0, sizeof(glm::mat4) * 2);
		memcpy(data, matrices, sizeof(matrices));
		viewProjBuffer[imageIndex]->unmap();
	};

	void GBufferPass::createGBufferImages() {
		GBufferPositionImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferNormalImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferAlbedoImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferMaterialImage.resize(MAX_FRAMES_IN_FLIGHT);
		
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			ImageCreateInfo positionInfo{};
			positionInfo.width = extent.width;
			positionInfo.height = extent.height;
			positionInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			positionInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			positionInfo.mipLevels = 1;
			positionInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			positionInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			positionInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferPositionImage[i] = std::make_unique<vkImage>(positionInfo, physicalDevice, device);

			ImageCreateInfo normalInfo{};
			normalInfo.width = extent.width;
			normalInfo.height = extent.height;
			normalInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			normalInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			normalInfo.mipLevels = 1;
			normalInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			normalInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			normalInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferNormalImage[i] = std::make_unique<vkImage>(normalInfo, physicalDevice, device);

			ImageCreateInfo albedoInfo{};
			albedoInfo.width = extent.width;
			albedoInfo.height = extent.height;
			albedoInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
			albedoInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			albedoInfo.mipLevels = 1;
			albedoInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			albedoInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			albedoInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferAlbedoImage[i] = std::make_unique<vkImage>(albedoInfo, physicalDevice, device);

			ImageCreateInfo materialInfo{};
			materialInfo.width = extent.width;
			materialInfo.height = extent.height;
			materialInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
			materialInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			materialInfo.mipLevels = 1;
			materialInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			materialInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			materialInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferMaterialImage[i] = std::make_unique<vkImage>(materialInfo, physicalDevice, device);
		}
	};
	void GBufferPass::createRenderPass(VkFormat depthImageFormat) {
		std::array<VkAttachmentDescription, 5> attachments{};
		//位置
		attachments[0].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		//法线
		attachments[1].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[1].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		//反射率
		attachments[2].format = VK_FORMAT_R8G8B8A8_SRGB;
		attachments[2].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[2].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[2].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		// 材质
		attachments[3].format = VK_FORMAT_R8G8B8A8_UNORM;
		attachments[3].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[3].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[3].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[3].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[3].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		// 深度
		attachments[4].format = depthImageFormat;
		attachments[4].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[4].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;        // 保留已有深度
		attachments[4].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;  // 后续不关心
		attachments[4].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		attachments[4].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		std::array<VkAttachmentReference, 4> colorRefs{};
		colorRefs[0].attachment = 0; colorRefs[0].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[1].attachment = 1; colorRefs[1].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[2].attachment = 2; colorRefs[2].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[3].attachment = 3; colorRefs[3].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkAttachmentReference depthRef{};
		depthRef.attachment = 4;
		depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = static_cast<uint32_t>(colorRefs.size());
		subpass.pColorAttachments = colorRefs.data();
		subpass.pDepthStencilAttachment = &depthRef;

		VkRenderPassCreateInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
		renderPassInfo.pAttachments = attachments.data();
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpass;

		VkResult res = vkCreateRenderPass(device, &renderPassInfo, nullptr, &GBufferRenderPass);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("GBuffer渲染通道创建失败");
		}
	};
	void GBufferPass::createPipelineLayout() {
		VkDescriptorSetLayoutBinding uboBinding{};
		uboBinding.binding = 0;
		uboBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		uboBinding.descriptorCount = 1;
		uboBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 1;
		pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout;
		VkResult res = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout);
		if (res != VK_SUCCESS) { throw std::runtime_error("创建GBuffer管线布局失败"); }
	};
	void GBufferPass::createFramebuffers(const std::vector<VkImageView>& depthImageViews) {
		framebuffers.resize(MAX_FRAMES_IN_FLIGHT);
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			std::array<VkImageView, 5> frameBufferAttachments = {
			GBufferPositionImage[i]->getView(),
			GBufferNormalImage[i]->getView(),
			GBufferAlbedoImage[i]->getView(),
			GBufferMaterialImage[i]->getView(),
			depthImageViews[i]
			};

			VkFramebufferCreateInfo fbInfo{};
			fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			fbInfo.renderPass = GBufferRenderPass;
			fbInfo.attachmentCount = static_cast<uint32_t>(frameBufferAttachments.size());
			fbInfo.pAttachments = frameBufferAttachments.data();
			fbInfo.width = extent.width;
			fbInfo.height = extent.height;
			fbInfo.layers = 1;

			VkResult res = vkCreateFramebuffer(device, &fbInfo, nullptr, &framebuffers[i]);
			if (res != VK_SUCCESS) {
				throw std::runtime_error("创建GBuffer帧缓冲区失败");
			}
		}
	};
	void GBufferPass::createDescriptorSetLayout() {
		VkDescriptorSetLayoutBinding binding{};

		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

		VkDescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		layoutInfo.bindingCount = 1;
		layoutInfo.pBindings = &binding;

		VkResult res = vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建gbuffer描述符布局失败");
		}
	};
	void GBufferPass::createDescriptorPool() {
		VkDescriptorPoolSize poolSize{};
		poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSize.descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

		VkDescriptorPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		poolInfo.poolSizeCount = 1;
		poolInfo.pPoolSizes = &poolSize;
		poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

		VkResult res = vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建GBuffer描述符集池失败");
		}
	};
	void GBufferPass::createDescriptor() {
		descriptorSet.resize(MAX_FRAMES_IN_FLIGHT);

		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			VkDescriptorSetAllocateInfo allocInfo{};
			allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
			allocInfo.descriptorPool = descriptorPool;
			allocInfo.descriptorSetCount = 1;
			allocInfo.pSetLayouts = &descriptorSetLayout;
			VkResult res = vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet[i]);
			if (res != VK_SUCCESS) {
				throw std::runtime_error("创建GBuffer描述符集失败");
			}
		}
	};
	void GBufferPass::updateDescriptorSets() {
		for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			VkDescriptorBufferInfo bufferInfo{};
			bufferInfo.buffer = viewProjBuffer[i]->getBuffer();
			bufferInfo.offset = 0;
			bufferInfo.range = sizeof(glm::mat4) * 2;   // view + proj

			VkWriteDescriptorSet write{};
			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.dstSet = descriptorSet[i];
			write.dstBinding = 0;                       // 对应着色器的 binding = 0
			write.descriptorCount = 1;
			write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			write.pBufferInfo = &bufferInfo;

			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		}
	};
	void GBufferPass::createPipeline() {
		std::optional<vkShader> gbufferVert = vkShader::fromFile("spv/gBuffer/gbufferVert.vs.spv", device);
		std::optional<vkShader> gbufferFrag = vkShader::fromFile("spv/gBuffer/gbufferFrag.frag.spv", device);

		VkPipelineShaderStageCreateInfo vertStage{};
		vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertStage.module = gbufferVert->getModule();
		vertStage.pName = "main";

		VkPipelineShaderStageCreateInfo fragStage{};
		fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragStage.module = gbufferFrag->getModule();
		fragStage.pName = "main";

		VkPipelineShaderStageCreateInfo shaderStages[] = { vertStage, fragStage };

		auto bindingDesc = Vertex::getBindingDescription();
		auto attrDescs = Vertex::getAttributeDescriptions();
		VkPipelineVertexInputStateCreateInfo vertexInput{};
		vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInput.vertexBindingDescriptionCount = 1;
		vertexInput.pVertexBindingDescriptions = &bindingDesc;
		vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(attrDescs.size());
		vertexInput.pVertexAttributeDescriptions = attrDescs.data();

		VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
		inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		inputAssembly.primitiveRestartEnable = VK_FALSE;

		VkPipelineViewportStateCreateInfo viewportState{};
		viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportState.viewportCount = 1;
		viewportState.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo rasterizer{};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterizer.lineWidth = 1.0f;

		VkPipelineMultisampleStateCreateInfo multisampling{};
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.sampleShadingEnable = VK_FALSE;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		VkPipelineDepthStencilStateCreateInfo depthStencil{};
		depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthStencil.depthTestEnable = VK_TRUE;
		depthStencil.depthWriteEnable = VK_TRUE;      // 可写深度，覆盖以保持正确性
		depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
		depthStencil.stencilTestEnable = VK_FALSE;

		// 单个颜色附件的混合状态
		VkPipelineColorBlendAttachmentState colorBlendAttachment{};
		colorBlendAttachment.blendEnable = VK_FALSE;
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT;

		// GBuffer 有 4 个颜色附件，创建 4 个同样的状态
		std::array<VkPipelineColorBlendAttachmentState, 4> colorBlendAttachments = {
			colorBlendAttachment, colorBlendAttachment,
			colorBlendAttachment, colorBlendAttachment
		};

		// 管线颜色混合状态
		VkPipelineColorBlendStateCreateInfo colorBlendState{};
		colorBlendState.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlendState.attachmentCount = static_cast<uint32_t>(colorBlendAttachments.size());
		colorBlendState.pAttachments = colorBlendAttachments.data();
		colorBlendState.logicOpEnable = VK_FALSE;

		std::vector<VkDynamicState> dynamic = {
			VK_DYNAMIC_STATE_VIEWPORT,
			VK_DYNAMIC_STATE_SCISSOR
		};
		VkPipelineDynamicStateCreateInfo dynamicCreateInfo{};
		dynamicCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicCreateInfo.dynamicStateCount = static_cast<uint32_t>(dynamic.size());
		dynamicCreateInfo.pDynamicStates = dynamic.data();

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
		pipelineInfo.pColorBlendState = &colorBlendState;
		pipelineInfo.pDynamicState = &dynamicCreateInfo;
		pipelineInfo.layout = pipelineLayout;
		pipelineInfo.renderPass = GBufferRenderPass;
		pipelineInfo.subpass = 0;

		VkResult res = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建GBuffer管线失败");
		}
	};
	void GBufferPass::initViewProjBuffer() {
		viewProjBuffer.resize(MAX_FRAMES_IN_FLIGHT);
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
			BufferCreateInfo uboInfo{};
			uboInfo.size = sizeof(glm::mat4) * 2;
			uboInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
			// 使用 HOST_VISIBLE 且 COHERENT，方便每帧直接映射更新
			uboInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

			viewProjBuffer[i] = std::make_unique<vkBuffer>(uboInfo, physicalDevice, device);
		}
	};
}