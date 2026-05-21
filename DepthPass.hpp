#pragma once
#include"IRenderPass.hpp"
#include"vkImage.hpp"
#include"vkShader.hpp"
#include "SceneStruct.hpp"

namespace doro {
	class DepthPass : public IRenderPass
	{
	public:
		 DepthPass() = default;
		 ~DepthPass();

		 void init(VkDevice device, VkPhysicalDevice physicalDevice, VkFormat swapchainImageFormat, VkExtent2D extent,
			 const std::vector<VkImageView>& swapchainImageViews, vkCommand& command);

		 void resize(VkExtent2D newExtent, const std::vector<VkImageView>& swapchainImageViews);

		 void record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& mesh, const glm::mat4& MVP)const;

		 void clean() override;

		 VkImageView getDepthImageView() const { return depthImage->getView(); }
		 VkFormat getDepthFormat() const { return depthFormat; }
	private:
		void createDepthImage();

		void createRenderPass(VkFormat swapchainImageFormat);

		void createFramebuffers(const std::vector<VkImageView>& swapchainImageViews);

		void createPipeline();
	private:
		static VkFormat findDepthFormat(VkPhysicalDevice dev);
	private:
		VkDevice device = VK_NULL_HANDLE;
		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkExtent2D extent{};

		VkFormat depthFormat{};
		std::unique_ptr<vkImage> depthImage;

		VkRenderPass renderPass = VK_NULL_HANDLE;
		std::vector<VkFramebuffer> frameBuffers;

		VkPipeline pipeline = VK_NULL_HANDLE;
		VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	};
}

