#pragma once
#include "IRenderPass.hpp"
#include "vkImage.hpp"
#include "vkSampler.hpp"
namespace doro {
	class LightPass : public IRenderPass
	{
	public:
		LightPass() = default;
		~LightPass();

		void init(VkDevice device, VkPhysicalDevice physicalDevice,VkExtent2D extent, 
			VkImageView positionView, VkImageView normalView, VkImageView albedoView, VkImageView materialView) ;

		void resize(VkExtent2D newExtent) ;

		void record(VkCommandBuffer cmd) const;

		void clean();

		void updateLightUBO(glm::vec4 direction, glm::vec4 color, glm::vec4 cameraPos);//三个参数分别是方向，颜色，强度
	private:
		void createLightImage();

		void createLightSampler();

		void createRenderPass();

		void createFramebuffers();

		void createLightUBObuffer();

		void createDescriptorSetLayout();

		void createPipelineLayout();

		void createDescriptor(VkImageView positionView, VkImageView normalView, VkImageView albedoView, VkImageView materialView);

		void createPipeline();

	private:
		VkDevice device{};
		VkPhysicalDevice physicalDevice{};
		VkExtent2D extent{};

		VkRenderPass LightRenderPass{};
		VkFramebuffer framebuffer{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		VkDescriptorSet descriptorSet{};

		std::unique_ptr<vkImage> hdrImage;

		std::unique_ptr<vkBuffer> lightUboBuffer;

		std::unique_ptr<vkSampler> sampler;
	};
}

