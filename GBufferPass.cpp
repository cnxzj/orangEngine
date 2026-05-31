#include "GBufferPass.hpp"
#include "myStruct.hpp"
#include "vkShader.hpp"
namespace doro {
	GBufferPass::~GBufferPass() {
		clean();
	};
	void GBufferPass::init(VkDevice dev, VkPhysicalDevice phyDevice, VkFormat depthImageFormat, VkExtent2D ext,
		const std::vector<VkImageView>& depthImageViews, int max_frame_in_flight,vkCommand& cmd,VkSampleCountFlagBits msaa) {
		device = dev;
		physicalDevice = phyDevice;
		extent = ext;
		MAX_FRAMES_IN_FLIGHT = max_frame_in_flight;

		createTextureImages(cmd);
		createGBufferImages(msaa);
		createSampler();

		createRenderPass(depthImageFormat,msaa);
		initViewProjBuffer();
		createFramebuffers(depthImageViews,msaa);

		createDescriptorSetLayout();
		createDescriptorPool();
		createDescriptor();
		updateDescriptorSets();

		createPipelineLayout();
		createPipeline(msaa);
	};
	void GBufferPass::resize(VkExtent2D newExtent, const std::vector<VkImageView>& depthImageViews, int NEW_MAX_FRAMES_IN_FLIGHT,VkSampleCountFlagBits msaa) {
		
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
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

		createGBufferImages(msaa);
		createFramebuffers(depthImageViews,msaa);
		updateDescriptorSets();
	};
	void GBufferPass::record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& meshes, const glm::mat4& V, const glm::mat4& P) const {
		VkRenderPassBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		beginInfo.renderPass = GBufferRenderPass;
		beginInfo.framebuffer = framebuffers[imageIndex];   // 离屏，非交换链
		beginInfo.renderArea = { {0, 0}, extent };

		std::array<VkClearValue, 11> clearValues{};
		clearValues[0].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // position
		clearValues[1].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // normal
		clearValues[2].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // albedo
		clearValues[3].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // material
		clearValues[4].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // emissive
		clearValues[5].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // position resolve (一般不清除)
		clearValues[6].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // normal resolve
		clearValues[7].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // albedo resolve
		clearValues[8].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // material resolve
		clearValues[9].color = { {0.0f, 0.0f, 0.0f, 0.0f} };  // emissive resolve
		clearValues[10].depthStencil = { 0.0f, 0 };             // depth (不清除)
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

		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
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

	void GBufferPass::createGBufferImages(VkSampleCountFlagBits msaa) {
		GBufferPositionImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferNormalImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferAlbedoImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferMaterialImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferEmissiveImage.resize(MAX_FRAMES_IN_FLIGHT);

		GBufferPositionResolveImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferNormalResolveImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferAlbedoResolveImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferMaterialResolveImage.resize(MAX_FRAMES_IN_FLIGHT);
		GBufferEmissiveResolveImage.resize(MAX_FRAMES_IN_FLIGHT);
		
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			ImageCreateInfo positionInfo{};
			positionInfo.width = extent.width;
			positionInfo.height = extent.height;
			positionInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			positionInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			positionInfo.mipLevels = 1;
			positionInfo.samples = msaa;
			positionInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			positionInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferPositionImage[i] = std::make_unique<vkImage>(positionInfo, physicalDevice, device);

			ImageCreateInfo normalInfo{};
			normalInfo.width = extent.width;
			normalInfo.height = extent.height;
			normalInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			normalInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			normalInfo.mipLevels = 1;
			normalInfo.samples = msaa;
			normalInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			normalInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferNormalImage[i] = std::make_unique<vkImage>(normalInfo, physicalDevice, device);

			ImageCreateInfo albedoInfo{};
			albedoInfo.width = extent.width;
			albedoInfo.height = extent.height;
			albedoInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
			albedoInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			albedoInfo.mipLevels = 1;
			albedoInfo.samples = msaa;
			albedoInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			albedoInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferAlbedoImage[i] = std::make_unique<vkImage>(albedoInfo, physicalDevice, device);

			ImageCreateInfo materialInfo{};
			materialInfo.width = extent.width;
			materialInfo.height = extent.height;
			materialInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
			materialInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			materialInfo.mipLevels = 1;
			materialInfo.samples = msaa;
			materialInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			materialInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferMaterialImage[i] = std::make_unique<vkImage>(materialInfo, physicalDevice, device);

			ImageCreateInfo emissiveInfo{};
			emissiveInfo.width = extent.width;
			emissiveInfo.height = extent.height;
			emissiveInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
			emissiveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			emissiveInfo.mipLevels = 1;
			emissiveInfo.samples = msaa;
			emissiveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			emissiveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferEmissiveImage[i] = std::make_unique<vkImage>(emissiveInfo, physicalDevice, device);
		}

		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			ImageCreateInfo positionResolveInfo{};
			positionResolveInfo.width = extent.width;
			positionResolveInfo.height = extent.height;
			positionResolveInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			positionResolveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			positionResolveInfo.mipLevels = 1;
			positionResolveInfo.samples = VK_SAMPLE_COUNT_1_BIT;  //单采样
			positionResolveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			positionResolveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferPositionResolveImage[i] = std::make_unique<vkImage>(positionResolveInfo, physicalDevice, device);

			ImageCreateInfo normalResolveInfo{};
			normalResolveInfo.width = extent.width;
			normalResolveInfo.height = extent.height;
			normalResolveInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
			normalResolveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			normalResolveInfo.mipLevels = 1;
			normalResolveInfo.samples = VK_SAMPLE_COUNT_1_BIT;  //单采样
			normalResolveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			normalResolveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferNormalResolveImage[i] = std::make_unique<vkImage>(normalResolveInfo, physicalDevice, device);

			ImageCreateInfo albedoResolveInfo{};
			albedoResolveInfo.width = extent.width;
			albedoResolveInfo.height = extent.height;
			albedoResolveInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
			albedoResolveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			albedoResolveInfo.mipLevels = 1;
			albedoResolveInfo.samples = VK_SAMPLE_COUNT_1_BIT;  //单采样
			albedoResolveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			albedoResolveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferAlbedoResolveImage[i] = std::make_unique<vkImage>(albedoResolveInfo, physicalDevice, device);

			ImageCreateInfo materialResolveInfo{};
			materialResolveInfo.width = extent.width;
			materialResolveInfo.height = extent.height;
			materialResolveInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
			materialResolveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			materialResolveInfo.mipLevels = 1;
			materialResolveInfo.samples = VK_SAMPLE_COUNT_1_BIT;  //单采样
			materialResolveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			materialResolveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferMaterialResolveImage[i] = std::make_unique<vkImage>(materialResolveInfo, physicalDevice, device);

			ImageCreateInfo emissiveResolveInfo{};
			emissiveResolveInfo.width = extent.width;
			emissiveResolveInfo.height = extent.height;
			emissiveResolveInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
			emissiveResolveInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
			emissiveResolveInfo.mipLevels = 1;
			emissiveResolveInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			emissiveResolveInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			emissiveResolveInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

			GBufferEmissiveResolveImage[i] = std::make_unique<vkImage>(emissiveResolveInfo, physicalDevice, device);
		}
	};
	void GBufferPass::createTextureImages(vkCommand& cmd) {
		createTextureImage(albedoTexture, "gltf/DamagedHelmetgltf/Default_albedo.jpg", cmd,false);
		createTextureImage(normalTexture, "gltf/DamagedHelmetgltf/Default_normal.jpg", cmd,false);
		createTextureImage(metalRoughTexture, "gltf/DamagedHelmetgltf/Default_metalRoughness.jpg", cmd,false);
		createTextureImage(aoTexture, "gltf/DamagedHelmetgltf/Default_AO.jpg", cmd,false);
		createTextureImage(emissiveTexture, "gltf/DamagedHelmetgltf/Default_emissive.jpg", cmd,true);
	};
	void GBufferPass::createSampler() {
		SamplerCreateInfo info{};
		info.minFilter = VK_FILTER_LINEAR;
		info.magFilter = VK_FILTER_LINEAR;
		info.mipLevels = 20;
		info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
		info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		info.maxAnisotropy = 1.0f;
		info.compareOp = VK_COMPARE_OP_NEVER;

		gbufferSampler = std::make_unique<vkSampler>(info, device);
	};
	void GBufferPass::createRenderPass(VkFormat depthImageFormat,VkSampleCountFlagBits msaa) {
		// 附件总数：5个颜色附件 + 5个Resolve附件 + 1个深度附件 = 11个
		std::array<VkAttachmentDescription, 11> attachments{};

		// ========== 多采样颜色附件（0-4）==========
		// 位置 (attachment 0)
		attachments[0].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[0].samples = msaa;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 多采样本体不需要存储
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 与Resolve附件保持一致

		// 法线 (attachment 1)
		attachments[1].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[1].samples = msaa;
		attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[1].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// 反照率 (attachment 2)
		attachments[2].format = VK_FORMAT_R8G8B8A8_SRGB;
		attachments[2].samples = msaa;
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[2].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// 材质 (attachment 3)
		attachments[3].format = VK_FORMAT_R8G8B8A8_UNORM;
		attachments[3].samples = msaa;
		attachments[3].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[3].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[3].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[3].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		
		//自发光
		attachments[4].format = VK_FORMAT_R8G8B8A8_SRGB;
		attachments[4].samples = msaa;
		attachments[4].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[4].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[4].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[4].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// ========== 单采样Resolve附件（5-9）==========
		// 位置Resolve (attachment 5)
		attachments[5].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[5].samples = VK_SAMPLE_COUNT_1_BIT;  // 单采样
		attachments[5].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[5].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[5].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[5].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; // 供后续Pass采样

		// 法线Resolve (attachment 6)
		attachments[6].format = VK_FORMAT_R16G16B16A16_SFLOAT;
		attachments[6].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[6].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[6].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[6].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[6].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		// 反照率Resolve (attachment 7)
		attachments[7].format = VK_FORMAT_R8G8B8A8_SRGB;
		attachments[7].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[7].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[7].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[7].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[7].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		// 材质Resolve (attachment 8)
		attachments[8].format = VK_FORMAT_R8G8B8A8_UNORM;
		attachments[8].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[8].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[8].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[8].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[8].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		//自发光Resolve (attachment 9)
		attachments[9].format = VK_FORMAT_R8G8B8A8_SRGB;
		attachments[9].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[9].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[9].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[9].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[9].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		// ========== 深度附件（10）==========
		attachments[10].format = depthImageFormat;
		attachments[10].samples = msaa;  // 深度也需要MSAA
		attachments[10].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;        // 保留已有深度
		attachments[10].storeOp = VK_ATTACHMENT_STORE_OP_STORE;  // 后续关心
		attachments[10].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		attachments[10].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		// ========== 附件引用 ==========
		// 多采样颜色附件引用
		std::array<VkAttachmentReference, 5> colorRefs{};
		colorRefs[0].attachment = 0; colorRefs[0].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[1].attachment = 1; colorRefs[1].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[2].attachment = 2; colorRefs[2].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[3].attachment = 3; colorRefs[3].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs[4].attachment = 4; colorRefs[4].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// Resolve附件引用
		std::array<VkAttachmentReference, 5> resolveRefs{};
		resolveRefs[0].attachment = 5; resolveRefs[0].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		resolveRefs[1].attachment = 6; resolveRefs[1].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		resolveRefs[2].attachment = 7; resolveRefs[2].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		resolveRefs[3].attachment = 8; resolveRefs[3].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		resolveRefs[4].attachment = 9; resolveRefs[4].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		// 深度附件引用
		VkAttachmentReference depthRef{};
		depthRef.attachment = 10;
		depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		// ========== 子通道 ==========
		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = static_cast<uint32_t>(colorRefs.size());
		subpass.pColorAttachments = colorRefs.data();
		subpass.pResolveAttachments = resolveRefs.data(); // 关联Resolve附件
		subpass.pDepthStencilAttachment = &depthRef;

		// ========== 渲染通道 ==========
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
		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 1;
		pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout;
		VkResult res = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout);
		if (res != VK_SUCCESS) { throw std::runtime_error("创建GBuffer管线布局失败"); }
	};
	void GBufferPass::createFramebuffers(const std::vector<VkImageView>& depthImageViews,VkSampleCountFlagBits msaa) {
		framebuffers.resize(MAX_FRAMES_IN_FLIGHT);
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			std::array<VkImageView, 11> frameBufferAttachments = {
				// 多采样颜色附件（0-4）
				GBufferPositionImage[i]->getView(),
				GBufferNormalImage[i]->getView(),
				GBufferAlbedoImage[i]->getView(),
				GBufferMaterialImage[i]->getView(),
				GBufferEmissiveImage[i]->getView(),

				// 单采样Resolve附件（5-9）
				GBufferPositionResolveImage[i]->getView(),
				GBufferNormalResolveImage[i]->getView(),
				GBufferAlbedoResolveImage[i]->getView(),
				GBufferMaterialResolveImage[i]->getView(),
				GBufferEmissiveResolveImage[i]->getView(),

				// 多采样深度附件（10）
				depthImageViews[i] // 注意：这个深度视图必须也是 4x MSAA 的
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
		std::array<VkDescriptorSetLayoutBinding, 6> bindings{}; // 增加到 6 个

		// binding 0：相机 UBO
		bindings[0].binding = 0;
		bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		bindings[0].descriptorCount = 1;
		bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

		// binding 1：反照率纹理
		bindings[1].binding = 1;
		bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[1].descriptorCount = 1;
		bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// binding 2：法线纹理
		bindings[2].binding = 2;
		bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[2].descriptorCount = 1;
		bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// binding 3：金属/粗糙度纹理
		bindings[3].binding = 3;
		bindings[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[3].descriptorCount = 1;
		bindings[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// binding 4：AO 纹理
		bindings[4].binding = 4;
		bindings[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[4].descriptorCount = 1;
		bindings[4].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// binding 5：自发光纹理
		bindings[5].binding = 5;
		bindings[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[5].descriptorCount = 1;
		bindings[5].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;


		VkDescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
		layoutInfo.pBindings = bindings.data();

		VkResult res = vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建gbuffer描述符布局失败");
		}
	};
	void GBufferPass::createDescriptorPool() {
		std::array<VkDescriptorPoolSize, 2> poolSizes{};
		poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSizes[0].descriptorCount = MAX_FRAMES_IN_FLIGHT;

		poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		poolSizes[1].descriptorCount = 5 * MAX_FRAMES_IN_FLIGHT;

		VkDescriptorPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
		poolInfo.pPoolSizes = poolSizes.data();
		poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

		VkResult res = vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建GBuffer描述符集池失败");
		}
	};
	void GBufferPass::createDescriptor() {
		descriptorSet.resize(MAX_FRAMES_IN_FLIGHT);

		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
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
		
		for (int idx = 0; idx < MAX_FRAMES_IN_FLIGHT; idx++) {
			VkDescriptorBufferInfo bufferInfo{};
			bufferInfo.buffer = viewProjBuffer[idx]->getBuffer();
			bufferInfo.offset = 0;
			bufferInfo.range = sizeof(glm::mat4) * 2;   // view + proj

			// 纹理图像信息
			std::array<VkDescriptorImageInfo, 5> textureInfos{};
			textureInfos[0].imageView = albedoTexture->getView();
			textureInfos[1].imageView = normalTexture->getView();
			textureInfos[2].imageView = metalRoughTexture->getView();
			textureInfos[3].imageView = aoTexture->getView();
			textureInfos[4].imageView = emissiveTexture->getView();

			for (int i = 0; i < 5; ++i) {
				textureInfos[i].sampler = gbufferSampler->getSampler(); // 使用你已有的 GBuffer 采样器
				textureInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			}

			VkWriteDescriptorSet camWrite{};
			camWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			camWrite.dstSet = descriptorSet[idx];
			camWrite.dstBinding = 0;                       // 对应着色器的 binding = 0
			camWrite.descriptorCount = 1;
			camWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			camWrite.pBufferInfo = &bufferInfo;

			std::array<VkWriteDescriptorSet, 5> texWrites{};
			for (int i = 0; i < 5; ++i) {
				texWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				texWrites[i].dstSet = descriptorSet[idx];
				texWrites[i].dstBinding = 1 + i; // binding 1~5
				texWrites[i].descriptorCount = 1;
				texWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				texWrites[i].pImageInfo = &textureInfos[i];
			}

			std::vector<VkWriteDescriptorSet> allWrites = { camWrite };
			for (int i = 0; i < 5; ++i) {
				allWrites.push_back(texWrites[i]);
			}

			vkUpdateDescriptorSets(device, static_cast<uint32_t>(allWrites.size()), allWrites.data(), 0, nullptr);
		};
	};
	void GBufferPass::createPipeline(VkSampleCountFlagBits msaa) {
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
		multisampling.rasterizationSamples = msaa;
		multisampling.minSampleShading = 1.0f;

		VkPipelineDepthStencilStateCreateInfo depthStencil{};
		depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthStencil.depthTestEnable = VK_TRUE;
		depthStencil.depthWriteEnable = VK_TRUE;      // 可写深度，覆盖以保持正确性
		depthStencil.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
		depthStencil.stencilTestEnable = VK_FALSE;

		// 单个颜色附件的混合状态
		VkPipelineColorBlendAttachmentState colorBlendAttachment{};
		colorBlendAttachment.blendEnable = VK_FALSE;
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT;

		// GBuffer 有 5 个颜色附件，创建 5 个同样的状态
		std::array<VkPipelineColorBlendAttachmentState, 5> colorBlendAttachments = {
			colorBlendAttachment, colorBlendAttachment,
			colorBlendAttachment, colorBlendAttachment,
			colorBlendAttachment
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
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); ++i) {
			BufferCreateInfo uboInfo{};
			uboInfo.size = sizeof(glm::mat4) * 2;
			uboInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
			// 使用 HOST_VISIBLE 且 COHERENT，方便每帧直接映射更新
			uboInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

			viewProjBuffer[i] = std::make_unique<vkBuffer>(uboInfo, physicalDevice, device);
		}
	};
	void GBufferPass::loadTexture(std::string texturePath, SDL_Surface*& rgbaSurface) {
		SDL_Surface* surface = IMG_Load(texturePath.c_str());
		if (!surface) { std::cout << "读取失败" << '\n'; }
		rgbaSurface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
		SDL_FreeSurface(surface);
	};
	void GBufferPass::createTextureImage(std::unique_ptr<vkImage>& textureImage,
		std::string texturePath,
		vkCommand& cmd,
		bool flipY = true) { // 默认为 true，通常只有法线/数据贴图不需要翻转
		SDL_Surface* rgbaSurface;
		loadTexture(texturePath, rgbaSurface);
		int texw = rgbaSurface->w, texh = rgbaSurface->h;
		int channels = 4; // SDL_PIXELFORMAT_RGBA32 固定为 4 通道
		void* pixels = rgbaSurface->pixels;
		if (!pixels) {
			throw std::runtime_error("加载图像失败");
		}

		// 根据 flipY 决定是否垂直翻转图像数据
		const void* uploadData = pixels;
		std::vector<uint8_t> flippedPixels;
		int rowSize = texw * channels;
		if (flipY) {
			flippedPixels.resize(rowSize * texh);
			uint8_t* srcRows = static_cast<uint8_t*>(pixels);
			for (int y = 0; y < texh; ++y) {
				// 将源数据的第 y 行复制到目标数据的倒数第 y 行
				memcpy(flippedPixels.data() + (texh - 1 - y) * rowSize,
					srcRows + y * rowSize,
					rowSize);
			}
			uploadData = flippedPixels.data();
		}

		ImageCreateInfo info{};
		info.width = texw;
		info.height = texh;
		info.format = VK_FORMAT_R8G8B8A8_SRGB;
		info.samples = VK_SAMPLE_COUNT_1_BIT;
		info.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		info.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
		info.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		info.mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texw, texh)))) + 1;

		try {
			textureImage = std::make_unique<vkImage>(info, physicalDevice, device);
			textureImage->upload(uploadData, static_cast<VkDeviceSize>(rowSize) * texh, cmd);
		}
		catch (const std::exception&) {
			SDL_FreeSurface(rgbaSurface);
			throw;
		}
		SDL_FreeSurface(rgbaSurface);
	}
}