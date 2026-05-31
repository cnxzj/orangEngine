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

		 void init(VkDevice device, VkPhysicalDevice physicalDevice, VkFormat swapchainImageFormat, VkExtent2D extent, int MAX_FRAMES_IN_FLIGHT,VkSampleCountFlagBits msaa,
			 const std::vector<VkImageView>& swapchainImageViews, vkCommand& command);

		 void resize(VkExtent2D newExtent, const std::vector<VkImageView>& swapchainImageViews);

		 void record(VkCommandBuffer cmd, uint32_t imageIndex, const std::vector<GPUMesh>& mesh, const glm::mat4& MVP)const;

		 void clean() override;

		 VkImageView getDepthImageView(uint32_t index) const { return depthImages[index]->getView(); }

		 std::vector<VkImageView> getDepthImageViews() const {
			 std::vector<VkImageView> DepthImageViews;
			 DepthImageViews.reserve(MAX_FRAMES_IN_FLIGHT);
			 for (auto& depthView : depthImages) {
				 DepthImageViews.emplace_back(depthView->getView());
			 }
			 return DepthImageViews;
		 };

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
		std::vector<std::unique_ptr<vkImage>> depthImages;

		VkRenderPass renderPass = VK_NULL_HANDLE;
		std::vector<VkFramebuffer> frameBuffers;

		VkPipeline pipeline = VK_NULL_HANDLE;
		VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

		int MAX_FRAMES_IN_FLIGHT = 1;

		VkSampleCountFlagBits MSAA = VK_SAMPLE_COUNT_4_BIT;
	};
}

