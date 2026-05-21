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
			VkImageView depthImageView);

		void resize(VkExtent2D newExtent,VkImageView DepthImageView);

		void record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& mesh, const glm::mat4& V, const glm::mat4& P) const;

		void clean() override;

		void updateCamera(const glm::mat4& view, const glm::mat4& proj);

		VkImageView getPositionImageView() const { return GBufferPositionImage->getView(); }
		VkImageView getNormalImageView() const { return GBufferNormalImage->getView(); }
		VkImageView getAlbedoImageView() const { return GBufferAlbedoImage->getView(); }
		VkImageView getMaterialImageView() const { return GBufferMaterialImage->getView(); }
	private:
		void createGBufferImages();

		void createRenderPass(VkFormat depthImageFormat);

		void createPipelineLayout();

		void createFramebuffers(VkImageView depthImageViews);

		void createPipeline();

		void createDescriptor();

		void initViewProjBuffer();
	private:
		VkDevice device = VK_NULL_HANDLE;
		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkExtent2D extent{};

		std::unique_ptr<vkImage> GBufferPositionImage;
		std::unique_ptr<vkImage> GBufferNormalImage;
		std::unique_ptr<vkImage> GBufferAlbedoImage;
		std::unique_ptr<vkImage> GBufferMaterialImage;

		VkRenderPass GBufferRenderPass{};
		VkFramebuffer framebuffer{};

		VkPipeline pipeline{};
		VkPipelineLayout pipelineLayout{};

		VkDescriptorSetLayout descriptorSetLayout{};
		VkDescriptorPool descriptorPool{};
		VkDescriptorSet descriptorSet{};

		std::unique_ptr<vkBuffer> viewProjBuffer;
	};
}

