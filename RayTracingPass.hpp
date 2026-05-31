#pragma once
#include"IRenderPass.hpp"

#include"vkBuffer.hpp"
#include"vkImage.hpp"
#include"vkSampler.hpp"

namespace doro {
	class RayTracingPass : public IRenderPass
	{
	public:
		RayTracingPass() = default;
		~RayTracingPass();

		void init( VkDevice device,
				   VkPhysicalDevice physicalDevice,
				   VkExtent2D extent,
				   int MAX_FRAMES_IN_FLIGHT,
				   const std::vector<VkImageView>& positionViews,
				   const std::vector<VkImageView>& normalViews,
				   const std::vector<VkImageView>& albedoViews,
				   const std::vector<VkImageView>& materialViews,
				   VkAccelerationStructureKHR tlas,
				   const std::vector<VkBuffer>& cameraBuffers,
				   VkBuffer materialBuffers);

		void resize(VkExtent2D newExtent, 
			const std::vector<VkImageView>& positionViews,
			const std::vector<VkImageView>& normalViews,
			const std::vector<VkImageView>& albedoViews,
			const std::vector<VkImageView>& materialViews,
			VkAccelerationStructureKHR tlas,
			const std::vector<VkBuffer>& cameraBuffers,
			VkBuffer materialBuffers);

		void record(VkCommandBuffer cmd,uint32_t index) const;

		void clean() override;

		VkImageView getOutputView(uint32_t index) const { return rayTracingImages[index]->getView(); }
		std::vector<VkImageView> getOutputViews() const {
			std::vector<VkImageView> rayTracingImageViews;
			rayTracingImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
				rayTracingImageViews.emplace_back(rayTracingImages[i]->getView());
			}
			return rayTracingImageViews;
		};
	private:
		// 创建用于输出的存储图像
		void createRayTracingImage();

		// 创建 GBuffer 纹理采样器
		void createSampler();

		// 创建着色器绑定表 (SBT)
		void createShaderBindingTable();

		// 创建资源描述符布局
		void createDescriptorSetLayout();

		//创建资源描述符池
		void createDescriptorPool();

		// 创建资源描述符
		void createDescriptorSet();

		void updateDescriptorSet(const std::vector<VkImageView>& positionViews,
			const std::vector<VkImageView>& normalViews,
			const std::vector<VkImageView>& albedoViews,
			const std::vector<VkImageView>& materialViews,
			VkAccelerationStructureKHR tlas,
			const std::vector<VkBuffer>& cameraBuffers,
			VkBuffer materialBuffers);

		// 创建光线追踪管线布局
		void createPipelineLayout();

		// 创建光线追踪管线
		void createPipeline();

	private:
		VkDevice device{};
		VkPhysicalDevice phyDevice{};
		VkExtent2D extent{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		std::vector<VkDescriptorSet> descriptorSet{};

		// 着色器绑定表 (SBT)
		std::unique_ptr<vkBuffer> sbtBuffer{};
		VkStridedDeviceAddressRegionKHR raygenRegion{};
		VkStridedDeviceAddressRegionKHR missRegion{};
		VkStridedDeviceAddressRegionKHR hitRegion{};
		VkStridedDeviceAddressRegionKHR callableRegion{}; // 未使用但需要占位

		// SBT 中各组的句柄大小和步长
		uint32_t sbtHandleSize = 0;
		uint32_t sbtHandleAlignment = 0;

		std::vector<std::unique_ptr<vkImage>> rayTracingImages{};

		std::unique_ptr<vkSampler> sampler{};

		int MAX_FRAMES_IN_FLIGHT = 1;
	};
}

