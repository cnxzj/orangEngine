#include "RayTracingPass.hpp"
#include "util.hpp"
#include "vkShader.hpp"
namespace doro {
	RayTracingPass::~RayTracingPass() {
		clean();
	};

	void RayTracingPass::init(
		VkDevice dev,
		VkPhysicalDevice physicalDevice,
		VkExtent2D et,
		int max_FRAMES_IN_FLIGHT,
		const std::vector<VkImageView>& positionViews,
		const std::vector<VkImageView>& normalViews,
		const std::vector<VkImageView>& albedoViews,
		const std::vector<VkImageView>& materialViews,
		VkAccelerationStructureKHR tlas,
		const std::vector<VkBuffer>& cameraBuffers,
		VkBuffer materialBuffers){
		device = dev;
		phyDevice = physicalDevice;
		extent = et;
		MAX_FRAMES_IN_FLIGHT = max_FRAMES_IN_FLIGHT;
		createRayTracingImage();
		createSampler();
		createDescriptorSetLayout();
		createDescriptorPool();
		createDescriptorSet();
		updateDescriptorSet(positionViews, normalViews, albedoViews, materialViews, tlas, cameraBuffers,materialBuffers);
		createPipelineLayout();
		createPipeline();
		createShaderBindingTable();
	}
	void RayTracingPass::resize(VkExtent2D newExtent,
		const std::vector<VkImageView>& positionViews,
		const std::vector<VkImageView>& normalViews,
		const std::vector<VkImageView>& albedoViews,
		const std::vector<VkImageView>& materialViews,
		VkAccelerationStructureKHR tlas,
		const std::vector<VkBuffer>& cameraBuffers,
		VkBuffer materialBuffers) {
		extent = newExtent;

		for (auto& image : rayTracingImages) {
			image.reset();
		}
		rayTracingImages.clear();
		createRayTracingImage();
		updateDescriptorSet(positionViews, normalViews, albedoViews, materialViews, tlas, cameraBuffers,materialBuffers);
	};
	void RayTracingPass::record(VkCommandBuffer cmd, uint32_t index) const {
		// ===== 第 1 步：将输出图像布局从 UNDEFINED 转为 GENERAL =====
		VkImageMemoryBarrier preBarrier{};
		preBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		preBarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		preBarrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
		preBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		preBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		preBarrier.image = rayTracingImages[index]->getImage();
		preBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		preBarrier.subresourceRange.baseMipLevel = 0;
		preBarrier.subresourceRange.levelCount = 1;
		preBarrier.subresourceRange.baseArrayLayer = 0;
		preBarrier.subresourceRange.layerCount = 1;
		preBarrier.srcAccessMask = 0;
		preBarrier.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;

		vkCmdPipelineBarrier(cmd,
			VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,       // 之前无操作
			VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, // 光线追踪着色器将写入
			0,
			0, nullptr,
			0, nullptr,
			1, &preBarrier);

		// ===== 第 2 步：绑定光线追踪管线 =====
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline);

		// ===== 第 3 步：绑定描述符集 =====
		vkCmdBindDescriptorSets(cmd,
			VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR,
			pipelineLayout,
			0, 1, &descriptorSet[index],
			0, nullptr);

		// ===== 第 4 步：发射光线 =====
		// SBT 区域：raygenRegion、missRegion、hitRegion、callableRegion 已在 createShaderBindingTable 中填充
		vkCmdTraceRaysKHR(cmd,
			&raygenRegion,   // RayGen 着色器区域
			&missRegion,     // Miss 着色器区域
			&hitRegion,      // Hit 着色器区域
			&callableRegion, // Callable 区域（未使用，大小为0）
			extent.width,    // 光线发射宽度（像素）
			extent.height,   // 光线发射高度（像素）
			1);              // 深度（通常为 1）

		// ===== 第 5 步：将输出图像布局从 GENERAL 转为 SHADER_READ_ONLY_OPTIMAL =====
		VkImageMemoryBarrier postBarrier{};
		postBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		postBarrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
		postBarrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		postBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		postBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		postBarrier.image = rayTracingImages[index]->getImage();
		postBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		postBarrier.subresourceRange.baseMipLevel = 0;
		postBarrier.subresourceRange.levelCount = 1;
		postBarrier.subresourceRange.baseArrayLayer = 0;
		postBarrier.subresourceRange.layerCount = 1;
		postBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
		postBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

		vkCmdPipelineBarrier(cmd,
			VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, // 光线追踪写入完成
			VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,        // 后续采样阶段
			0,
			0, nullptr,
			0, nullptr,
			1, &postBarrier);
	};
	void RayTracingPass::clean() {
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
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			descriptorSet[i] = VK_NULL_HANDLE;
		}
		sbtBuffer.reset();
		sampler.reset();
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			rayTracingImages[i].reset();
		}
		rayTracingImages.clear();
	}

	void RayTracingPass::createRayTracingImage() {
		ImageCreateInfo imageInfo{};
		imageInfo.width = extent.width;
		imageInfo.height = extent.height;
		imageInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
		imageInfo.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.mipLevels = 1;
		imageInfo.aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
		imageInfo.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

		rayTracingImages.resize(MAX_FRAMES_IN_FLIGHT);
		for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
			rayTracingImages[i] = std::make_unique<vkImage>(imageInfo, phyDevice, device);
		}
	};
	void RayTracingPass::createSampler() {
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
	void RayTracingPass::createShaderBindingTable() {
		//查询属性
		VkPhysicalDeviceRayTracingPipelinePropertiesKHR rtProps{};
		rtProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
		
		VkPhysicalDeviceProperties2 prpos2{};
		prpos2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
		prpos2.pNext = &rtProps;
		vkGetPhysicalDeviceProperties2(phyDevice, &prpos2);

		sbtHandleSize = rtProps.shaderGroupHandleSize;
		sbtHandleAlignment = rtProps.shaderGroupHandleAlignment;

		uint32_t baseAlignment = rtProps.shaderGroupBaseAlignment;

		// 计算各区域大小（每个区域至少包含 1 个句柄，并按对齐调整）
		uint32_t raygenSize = static_cast<uint32_t>(align_up(sbtHandleSize, baseAlignment));
		uint32_t missSize = static_cast<uint32_t>(align_up(sbtHandleSize, baseAlignment));
		uint32_t hitSize = static_cast<uint32_t>(align_up(sbtHandleSize, baseAlignment));
		uint32_t callableSize = 0; // 不用可调用着色器

		VkDeviceSize sbtBufferSize = static_cast<VkDeviceSize>(raygenSize + missSize + hitSize + callableSize);
		BufferCreateInfo stbBufferInfo{};
		stbBufferInfo.size = sbtBufferSize;
		stbBufferInfo.usage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
							  VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR;
		stbBufferInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

		//初始化stb缓冲区
		sbtBuffer = std::make_unique<vkBuffer>(stbBufferInfo, phyDevice, device);
		
		//获取所有着色器组句柄
		std::vector<uint8_t> handles(sbtHandleSize * 3); // 3 个组：RayGen, Miss, Hit
		vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, 0, 3, handles.size(), handles.data());
		
		//映射并拷贝缓冲区句柄
		void* sbtData = sbtBuffer->map(0, sbtBufferSize);
		memcpy(static_cast<uint8_t*>(sbtData), handles.data(), sbtHandleSize);
		memcpy(static_cast<uint8_t*>(sbtData) + raygenSize, handles.data() + sbtHandleSize, sbtHandleSize);
		memcpy(static_cast<uint8_t*>(sbtData) + raygenSize + missSize, handles.data() + sbtHandleSize * 2, sbtHandleSize);
		sbtBuffer->unmap();

		//获取 SBT 缓冲区设备地址
		VkBufferDeviceAddressInfo addrInfo{};
		addrInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
		addrInfo.buffer = sbtBuffer->getBuffer();
		VkDeviceAddress sbtAddress = vkGetBufferDeviceAddress(device, &addrInfo);
		
		// 填充区域描述
		raygenRegion.stride = raygenSize;
		raygenRegion.size = raygenSize;
		raygenRegion.deviceAddress = sbtAddress;

		missRegion.stride = missSize;
		missRegion.size = missSize;
		missRegion.deviceAddress = sbtAddress + raygenSize;

		hitRegion.stride = hitSize;
		hitRegion.size = hitSize;
		hitRegion.deviceAddress = sbtAddress + raygenSize + missSize;

		callableRegion.stride = 0;
		callableRegion.size = 0;
		callableRegion.deviceAddress = 0;
	};	
	void RayTracingPass::createDescriptorSetLayout() {
		std::array<VkDescriptorSetLayoutBinding, 8> bindings{};
		// binding 0：输出存储图像
		bindings[0].binding = 0;
		bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		bindings[0].descriptorCount = 1;
		bindings[0].stageFlags =  VK_SHADER_STAGE_RAYGEN_BIT_KHR
								| VK_SHADER_STAGE_MISS_BIT_KHR
								| VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;

		// binding 1：相机 UBO
		bindings[1].binding = 1;
		bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		bindings[1].descriptorCount = 1;
		bindings[1].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 2：GBuffer 位置纹理
		bindings[2].binding = 2;
		bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[2].descriptorCount = 1;
		bindings[2].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 3：GBuffer 法线纹理
		bindings[3].binding = 3;
		bindings[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[3].descriptorCount = 1;
		bindings[3].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 4：顶层加速结构 (TLAS)
		bindings[4].binding = 4;
		bindings[4].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
		bindings[4].descriptorCount = 1;
		bindings[4].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 5：GBuffer 反照率纹理
		bindings[5].binding = 5;
		bindings[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[5].descriptorCount = 1;
		bindings[5].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 6：GBuffer 材质纹理
		bindings[6].binding = 6;
		bindings[6].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[6].descriptorCount = 1;
		bindings[6].stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

		// binding 7：材质缓冲区（存储缓冲区，在命中着色器中访问）
		bindings[7].binding = 7;
		bindings[7].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		bindings[7].descriptorCount = 1;
		bindings[7].stageFlags = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;

		//创建描述符布局
		VkDescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
		layoutInfo.pBindings = bindings.data();
		vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout);
	};
	void RayTracingPass::createDescriptorPool() {
		//创建描述符池
		std::array<VkDescriptorPoolSize, 5> poolSizes{};
		poolSizes[0].type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		poolSizes[0].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
		poolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSizes[1].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
		poolSizes[2].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		poolSizes[2].descriptorCount = static_cast<uint32_t>(4 * MAX_FRAMES_IN_FLIGHT);
		poolSizes[3].type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
		poolSizes[3].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
		poolSizes[4].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		poolSizes[4].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

		VkDescriptorPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
		poolInfo.pPoolSizes = poolSizes.data();
		poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
		vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool);
	};
	void RayTracingPass::createDescriptorSet()
	{
		descriptorSet.resize(MAX_FRAMES_IN_FLIGHT);
		for (uint32_t idx = 0; idx < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); idx++) {
			// 分配描述符集
			VkDescriptorSetAllocateInfo allocInfo{};
			allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
			allocInfo.descriptorPool = descriptorPool;
			allocInfo.descriptorSetCount = 1;
			allocInfo.pSetLayouts = &descriptorSetLayout;
			vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet[idx]);
		}
		
	};
	void RayTracingPass::updateDescriptorSet(const std::vector<VkImageView>& positionViews,
		const std::vector<VkImageView>& normalViews,
		const std::vector<VkImageView>& albedoViews,
		const std::vector<VkImageView>& materialViews,
		VkAccelerationStructureKHR tlas,
		const std::vector<VkBuffer>& cameraBuffers,
		VkBuffer materialBuffers) {
		for (uint32_t idx = 0; idx < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); idx++) {
			// 准备资源信息，用于更新描述符集
			// 输出存储图像
			VkDescriptorImageInfo outputImageInfo{};
			outputImageInfo.imageView = rayTracingImages[idx]->getView();
			outputImageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;

			// 相机 UBO
			VkDescriptorBufferInfo cameraBufferInfo{};
			cameraBufferInfo.buffer = cameraBuffers[idx];
			cameraBufferInfo.offset = 0;
			cameraBufferInfo.range = sizeof(glm::mat4) * 2 + sizeof(glm::vec4);

			// GBuffer 纹理
			VkDescriptorImageInfo imageInfos[4]{};
			imageInfos[0].imageView = positionViews[idx];
			imageInfos[1].imageView = normalViews[idx];
			imageInfos[2].imageView = albedoViews[idx];
			imageInfos[3].imageView = materialViews[idx];
			for (int i = 0; i < 4; ++i) {
				imageInfos[i].sampler = sampler->getSampler();
				imageInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			}

			// TLAS
			VkWriteDescriptorSetAccelerationStructureKHR asInfo{};
			asInfo.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
			asInfo.accelerationStructureCount = 1;
			asInfo.pAccelerationStructures = &tlas;

			// 材质缓冲区
			VkDescriptorBufferInfo materialBufferInfo{};
			materialBufferInfo.buffer = materialBuffers;
			materialBufferInfo.offset = 0;
			materialBufferInfo.range = VK_WHOLE_SIZE;

			//更新描述符集
			std::array<VkWriteDescriptorSet, 8> writes{};

			writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[0].dstSet = descriptorSet[idx];
			writes[0].dstBinding = 0;
			writes[0].descriptorCount = 1;
			writes[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			writes[0].pImageInfo = &outputImageInfo;

			writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[1].dstSet = descriptorSet[idx];
			writes[1].dstBinding = 1;
			writes[1].descriptorCount = 1;
			writes[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			writes[1].pBufferInfo = &cameraBufferInfo;

			writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[2].dstSet = descriptorSet[idx];
			writes[2].dstBinding = 2;
			writes[2].descriptorCount = 1;
			writes[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writes[2].pImageInfo = &imageInfos[0];

			writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[3].dstSet = descriptorSet[idx];
			writes[3].dstBinding = 3;
			writes[3].descriptorCount = 1;
			writes[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writes[3].pImageInfo = &imageInfos[1];

			writes[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[4].dstSet = descriptorSet[idx];
			writes[4].dstBinding = 5;
			writes[4].descriptorCount = 1;
			writes[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writes[4].pImageInfo = &imageInfos[2];

			writes[5].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[5].dstSet = descriptorSet[idx];
			writes[5].dstBinding = 6;
			writes[5].descriptorCount = 1;
			writes[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writes[5].pImageInfo = &imageInfos[3];

			writes[6].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[6].dstSet = descriptorSet[idx];
			writes[6].dstBinding = 4;
			writes[6].descriptorCount = 1;
			writes[6].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
			writes[6].pNext = &asInfo;

			writes[7].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[7].dstSet = descriptorSet[idx];
			writes[7].dstBinding = 7;
			writes[7].descriptorCount = 1;
			writes[7].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			writes[7].pBufferInfo = &materialBufferInfo;

			vkUpdateDescriptorSets(device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
		}
	};
	void RayTracingPass::createPipelineLayout() {
		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 1;
		pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout;
		VkResult res = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout);

		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建RayTracing管线布局失败");
		}
	};
	void RayTracingPass::createPipeline() {
		vkShader raygenShader = vkShader::fromFile("spv/rayTracing/raygen.rgen.spv",device);
		vkShader missShader = vkShader::fromFile("spv/rayTracing/miss.rmiss.spv", device);
		vkShader closesthitShader = vkShader::fromFile("spv/rayTracing/closesthit.rchit.spv", device);

		VkPipelineShaderStageCreateInfo raygentStage{};
		raygentStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		raygentStage.stage = VK_SHADER_STAGE_RAYGEN_BIT_KHR;
		raygentStage.module = raygenShader.getModule();
		raygentStage.pName = "main";
		VkPipelineShaderStageCreateInfo missStage{};
		missStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		missStage.stage = VK_SHADER_STAGE_MISS_BIT_KHR;
		missStage.module = missShader.getModule();
		missStage.pName = "main";
		VkPipelineShaderStageCreateInfo closesthitStage{};
		closesthitStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		closesthitStage.stage = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
		closesthitStage.module = closesthitShader.getModule();
		closesthitStage.pName = "main";

		std::array<VkPipelineShaderStageCreateInfo,3> shaderStages = {raygentStage , missStage ,closesthitStage};

		// 定义着色器组
		std::array<VkRayTracingShaderGroupCreateInfoKHR, 3> groups{};

		groups[0].sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
		groups[0].type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
		groups[0].generalShader = 0;
		groups[0].closestHitShader = VK_SHADER_UNUSED_KHR;
		groups[0].anyHitShader = VK_SHADER_UNUSED_KHR;
		groups[0].intersectionShader = VK_SHADER_UNUSED_KHR;

		groups[1].sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
		groups[1].type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
		groups[1].generalShader = 1;               
		groups[1].closestHitShader = VK_SHADER_UNUSED_KHR;
		groups[1].anyHitShader = VK_SHADER_UNUSED_KHR;
		groups[1].intersectionShader = VK_SHADER_UNUSED_KHR;

		groups[2].sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
		groups[2].type = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
		groups[2].generalShader = VK_SHADER_UNUSED_KHR;
		groups[2].closestHitShader = 2;            
		groups[2].anyHitShader = VK_SHADER_UNUSED_KHR;
		groups[2].intersectionShader = VK_SHADER_UNUSED_KHR;

		VkRayTracingPipelineCreateInfoKHR pipelineInfo{};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR;
		pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
		pipelineInfo.pStages = shaderStages.data();       
		pipelineInfo.groupCount = static_cast<uint32_t>(groups.size());
		pipelineInfo.pGroups = groups.data();
		pipelineInfo.maxPipelineRayRecursionDepth = 1; // 初期设为 1（无递归）
		pipelineInfo.layout = pipelineLayout;         

		VkResult res =  vkCreateRayTracingPipelinesKHR(device, VK_NULL_HANDLE, VK_NULL_HANDLE,1, &pipelineInfo, nullptr, &pipeline);
		if (res != VK_SUCCESS) {
			throw std::runtime_error("创建光线追踪管线失败");
		}
	};
}