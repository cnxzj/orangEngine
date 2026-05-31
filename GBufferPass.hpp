#pragma once
#include"IRenderPass.hpp"
#include"vkImage.hpp"
#include"vkSampler.hpp"
#include"vkCommand.hpp"
#include"SDL_image.h"
#include"volk.h"

namespace doro {
	class GBufferPass : public IRenderPass
	{
	public:
		GBufferPass() = default;
		~GBufferPass();

		void init(VkDevice device, VkPhysicalDevice physicalDevice, VkFormat depthImageFormat, VkExtent2D extent,
			const std::vector<VkImageView>& depthImageViews,int MAX_FRAMES_IN_FLIGHT, vkCommand& cmd,VkSampleCountFlagBits msaa);

		void resize(VkExtent2D newExtent, const std::vector<VkImageView>& depthImageViews, int MAX_FRAMES_IN_FLIGHT, VkSampleCountFlagBits msaa);

		void record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& mesh, const glm::mat4& V, const glm::mat4& P) const;

		void clean() override;

		void updateCamera(uint32_t imageIndex, const glm::mat4& view,const glm::mat4& proj);

		VkImageView getPositionImageView(uint32_t index) const { return GBufferPositionResolveImage[index]->getView(); }
		VkImageView getNormalImageView(uint32_t index) const { return GBufferNormalResolveImage[index]->getView(); }
		VkImageView getAlbedoImageView(uint32_t index) const { return GBufferAlbedoResolveImage[index]->getView(); }
		VkImageView getMaterialImageView(uint32_t index) const { return GBufferMaterialResolveImage[index]->getView(); }
		VkImageView getEmissiveImageView(uint32_t index) const { return GBufferEmissiveResolveImage[index]->getView(); }

		std::vector<VkImageView> getPositionImageViews() const {
			std::vector<VkImageView> PositionImageViews;
			PositionImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& positionImageView : GBufferPositionResolveImage) {
				PositionImageViews.emplace_back(positionImageView->getView());
			}
			return PositionImageViews;
		}
		std::vector<VkImageView> getNormalImageViews() const {
			std::vector<VkImageView> NormalImageViews;
			NormalImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& normalImageView : GBufferNormalResolveImage) {
				NormalImageViews.emplace_back(normalImageView->getView());
			}
			return NormalImageViews;
		}
		std::vector<VkImageView> getAlbedoImageViews() const {
			std::vector<VkImageView> AlbedoImageViews;
			AlbedoImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& albedoImageView : GBufferAlbedoResolveImage) {
				AlbedoImageViews.emplace_back(albedoImageView->getView());
			}
			return AlbedoImageViews;
		}
		std::vector<VkImageView> getMaterialImageViews() const {
			std::vector<VkImageView> MaterialImageViews;
			MaterialImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& materialImageView : GBufferMaterialResolveImage) {
				MaterialImageViews.emplace_back(materialImageView->getView());
			}
			return MaterialImageViews;
		}
		std::vector<VkImageView> getEmissiveImageViews() const {
			std::vector<VkImageView> EmissiveImageViews;
			EmissiveImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			for (auto& emissiveImageView : GBufferEmissiveResolveImage) {
				EmissiveImageViews.emplace_back(emissiveImageView->getView());
			}
			return EmissiveImageViews;
		}
	private:
		void createGBufferImages(VkSampleCountFlagBits msaa);

		void createTextureImages(vkCommand& cmd);

		void createSampler();

		void createRenderPass(VkFormat depthImageFormat,VkSampleCountFlagBits msaa);

		void initViewProjBuffer();

		void createFramebuffers(const std::vector<VkImageView>& depthImageViews,VkSampleCountFlagBits msaa);

		void createDescriptorSetLayout();

		void createDescriptorPool();

		void createDescriptor();

		void updateDescriptorSets();

		void createPipelineLayout();

		void createPipeline(VkSampleCountFlagBits msaa);
	private:
		void loadTexture(std::string texturePath, SDL_Surface*& rgbaSurface);
	
		void createTextureImage(std::unique_ptr<vkImage>& textureImage,std::string texturePath,vkCommand& cmd, bool is);
	private:
		VkDevice device = VK_NULL_HANDLE;
		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkExtent2D extent{};

		std::vector<std::unique_ptr<vkImage>> GBufferPositionImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferNormalImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferAlbedoImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferMaterialImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferEmissiveImage{};

		std::vector<std::unique_ptr<vkImage>> GBufferPositionResolveImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferNormalResolveImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferAlbedoResolveImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferMaterialResolveImage{};
		std::vector<std::unique_ptr<vkImage>> GBufferEmissiveResolveImage{};

		std::unique_ptr<vkImage> albedoTexture{};
		std::unique_ptr<vkImage> normalTexture{};
		std::unique_ptr<vkImage> metalRoughTexture{};
		std::unique_ptr<vkImage> aoTexture{};
		std::unique_ptr<vkImage> emissiveTexture{};

		std::unique_ptr<vkSampler> gbufferSampler{};

		VkRenderPass GBufferRenderPass{};
		std::vector<VkFramebuffer> framebuffers{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		std::vector <VkDescriptorSet> descriptorSet{};

		std::vector<std::unique_ptr<vkBuffer>> viewProjBuffer{};

		int MAX_FRAMES_IN_FLIGHT = 1;
	};
}

