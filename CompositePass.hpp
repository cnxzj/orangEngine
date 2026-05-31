#pragma once
#include "IRenderPass.hpp"
#include"vkBuffer.hpp"
#include"vkImage.hpp"
#include"vkSampler.hpp"
namespace doro {
	class CompositePass : public IRenderPass
	{
	public:
		CompositePass() = default;
		~CompositePass();

		void init(VkDevice dev,VkPhysicalDevice phyDev, VkExtent2D ext, VkFormat swapchainFormat, int MAX_FRAMES_IN_FLIGHT,
			const std::vector<VkImageView>& swapchainImageViews, 
			const std::vector<VkImageView>& directLightView, const std::vector<VkImageView>& indirectLightView,
			const std::vector<VkImageView>& emissivleViews);
		void resize(VkExtent2D newExtent, const std::vector<VkImageView>& swapchainImageViews, 
			const std::vector<VkImageView>& directLightView, const std::vector<VkImageView>& indirectLightView, 
			const std::vector<VkImageView>& emissivleViews);
		void record(VkCommandBuffer cmd,uint32_t imageIndex, uint32_t currFrame);
		void clean() override;

	private:
		void createRescueImage();

		void createRenderPass(VkFormat swapchainFormat);

		void createFramebuffers(const std::vector<VkImageView>& swapchainImageViews);

		void createSampler();

		void createDescriptorSetLayout();

		void createDescriptorSetPool();

		void createDescriptorSet();

		void updateDescriptor(
			const std::vector<VkImageView>& directLightViews,
			const std::vector<VkImageView>& indirectLightViews,
			const std::vector<VkImageView>& emissivleViews);
		
		void createPipelineLayout();
		
		void createPipeline();
	private:
		VkDevice device{};
		VkPhysicalDevice physicalDevice{};
		VkExtent2D extent{};

		VkRenderPass renderPass{};
		std::vector<VkFramebuffer> frameBuffers{};

		VkPipelineLayout pipelineLayout{};
		VkPipeline pipeline{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorSetPool{};
		std::vector<VkDescriptorSet> descriptorSet{};

		std::unique_ptr<vkImage> rescueImage;
		std::unique_ptr<vkSampler> sampler;

		int MAX_FRAMES_IN_FLIGHT = 1;
	};
}

