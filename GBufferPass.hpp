#pragma once
#include"IRenderPass.hpp"
#include"vkImage.hpp"
namespace doro {
	class GBufferPass : public IRenderPass
	{
	public:
		GBufferPass() = default;
		~GBufferPass();

		void init(VkDevice device, VkPhysicalDevice physicalDevice, VkFormat depthImageFormat, VkExtent2D extent,
			const std::vector<VkImageView>& depthImageViews,int MAX_FRAMES_IN_FLIGHT);

		void resize(VkExtent2D newExtent, const std::vector<VkImageView>& depthImageViews, int MAX_FRAMES_IN_FLIGHT);

		void record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& mesh, const glm::mat4& V, const glm::mat4& P) const;

		void clean() override;

		void updateCamera(uint32_t imageIndex, const glm::mat4& view,const glm::mat4& proj);

		VkImageView getPositionImageView(uint32_t index) const { return GBufferPositionImage[index]->getView(); }
		VkImageView getNormalImageView(uint32_t index) const { return GBufferNormalImage[index]->getView(); }
		VkImageView getAlbedoImageView(uint32_t index) const { return GBufferAlbedoImage[index]->getView(); }
		VkImageView getMaterialImageView(uint32_t index) const { return GBufferMaterialImage[index]->getView(); }

		std::vector<VkImageView> getPositionImageViews() const {
			std::vector<VkImageView> PositionImageViews;
			PositionImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& positionImageView : GBufferPositionImage) {
				PositionImageViews.emplace_back(positionImageView->getView());
			}
			return PositionImageViews;
		}
		std::vector<VkImageView> getNormalImageViews() const {
			std::vector<VkImageView> NormalImageViews;
			NormalImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& normalImageView : GBufferNormalImage) {
				NormalImageViews.emplace_back(normalImageView->getView());
			}
			return NormalImageViews;
		}
		std::vector<VkImageView> getAlbedoImageViews() const {
			std::vector<VkImageView> AlbedoImageViews;
			AlbedoImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& albedoImageView : GBufferMaterialImage) {
				AlbedoImageViews.emplace_back(albedoImageView->getView());
			}
			return AlbedoImageViews;
		}
		std::vector<VkImageView> getMaterialImageViews() const {
			std::vector<VkImageView> MaterialImageViews;
			MaterialImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& materialImageView : GBufferPositionImage) {
				MaterialImageViews.emplace_back(materialImageView->getView());
			}
			return MaterialImageViews;
		}
	private:
		void createGBufferImages();

		void createRenderPass(VkFormat depthImageFormat);

		void initViewProjBuffer();

		void createFramebuffers(const std::vector<VkImageView>& depthImageViews);

		void createDescriptorSetLayout();

		void createDescriptorPool();

		void createDescriptor();

		void updateDescriptorSets();

		void createPipelineLayout();

		void createPipeline();
		
	private:
		VkDevice device = VK_NULL_HANDLE;
		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkExtent2D extent{};

		std::vector<std::unique_ptr<vkImage>> GBufferPositionImage;
		std::vector<std::unique_ptr<vkImage>> GBufferNormalImage;
		std::vector<std::unique_ptr<vkImage>> GBufferAlbedoImage;
		std::vector<std::unique_ptr<vkImage>> GBufferMaterialImage;

		VkRenderPass GBufferRenderPass{};
		std::vector<VkFramebuffer> framebuffers{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		std::vector <VkDescriptorSet> descriptorSet{};

		std::vector<std::unique_ptr<vkBuffer>> viewProjBuffer;

		int MAX_FRAMES_IN_FLIGHT = 1;
	};
}

