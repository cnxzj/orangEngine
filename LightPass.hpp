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

		void init(VkDevice device, VkPhysicalDevice physicalDevice,VkExtent2D extent, int MAX_FRAMES_IN_FLIGHT,
			const std::vector<VkImageView>& positionViews, const std::vector<VkImageView>& normalViews, 
			const std::vector<VkImageView>& albedoViews, const std::vector<VkImageView>& materialViews) ;

		void resize(VkExtent2D newExtent, int new_max_frames_in_flight, const std::vector<VkImageView>& positionViews, const std::vector<VkImageView>& normalViews,
			const std::vector<VkImageView>& albedoViews, const std::vector<VkImageView>& materialViews) ;

		void record(VkCommandBuffer cmd,uint32_t index) const;

		void clean() override;

		void updateLightUBO(glm::vec4 direction, glm::vec4 color, glm::vec4 cameraPos,uint32_t index);//参数分别是方向，颜色，强度,飞行帧索引

		VkBuffer getLightBuffer(uint32_t index)const { return lightUboBuffers[index]->getBuffer(); };

		VkImageView getHdrView(uint32_t index) const { return hdrImages[index]->getView(); };
		std::vector<VkImageView> getHdrViews() const {
			std::vector<VkImageView> HdrViews;
			HdrViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
				HdrViews.emplace_back(hdrImages[i]->getView());
			}
			return HdrViews;
		};
	private:
		void createLightImage();

		void createLightSampler();

		void createRenderPass();

		void createFramebuffers();

		void createLightUBObuffer();

		void createDescriptorSetLayout();

		void createDescriptorPool();

		void createPipelineLayout();

		void createDescriptor();

		void updateDesciptorSets(const std::vector<VkImageView>& positionViews, const std::vector<VkImageView>& normalViews,
			const std::vector<VkImageView>& albedoViews, const std::vector<VkImageView>& materialViews);


		void createPipeline();

	private:
		VkDevice device{};
		VkPhysicalDevice physicalDevice{};
		VkExtent2D extent{};

		VkRenderPass LightRenderPass{};
		std::vector<VkFramebuffer> framebuffers{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		std::vector<VkDescriptorSet> descriptorSet{};

		std::vector<std::unique_ptr<vkImage>> hdrImages;

		std::vector<std::unique_ptr<vkBuffer>> lightUboBuffers;

		std::unique_ptr<vkSampler> sampler;

		int MAX_FRAMES_IN_FLIGHT = 1;
	};
}

