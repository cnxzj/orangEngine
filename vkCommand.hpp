#pragma once
#include <volk.h>
#include<functional>
#include<iostream>
namespace doro {
	class vkCommand
	{
	public:
		vkCommand() = default;
		~vkCommand();
		//初始化命令接口类
		void vkCommandInit(VkDevice logicalDevice, VkCommandPool commandpool, VkQueue graphicsqueue,VkQueue presentqueue,int maxframes);
		//单次命令提交
		void executeImmediate(std::function<void(VkCommandBuffer)>&& recordFunc);

		VkSemaphore getImageAvailableSemaphore(uint32_t index) const {
			return imageAvailableSemaphores[index];
		}
		VkSemaphore getRenderFinishedSemaphore(uint32_t index) const {
			return renderFinishedSemaphores[index];
		}
		VkFence getInFlightFences(uint32_t index) const {
			return inFlightFences[index];
		};
	private:
		//创建命令缓冲区
		void createCommandBuffers();
		//创建信号同步
		void createSyncObjects();
	public:
		//获取当前帧的命令缓冲区
		VkCommandBuffer beginFrame(uint32_t imageIndex);
		//提交当前帧到图形队列，并完成同步信号量的衔接
		VkResult submitFrame(uint32_t currFamge, uint32_t imageIndex);
		//将渲染完成的图像呈现到屏幕
		VkResult presentFrame(uint32_t currFamge,uint32_t imageIndex, VkSwapchainKHR swapchain);
	private:
		VkDevice device{};
		VkCommandPool commandPool{};
		VkQueue graphicsQueue{};
		VkQueue presentQueue{};

		int MAX_FRAMES_IN_FLIGHT = 2;						//最大同时飞行的帧，这是很直观的翻译，理解为交换链会同时处理多少帧图片，默认支持2，交换链初始化时重新赋值
		std::vector<VkCommandBuffer> commandBuffers;		//命令缓冲区数组，交换链中每个图像都应该有对应缓冲区，这里配置

		std::vector <VkSemaphore> imageAvailableSemaphores;//图像可用信号量数组,方向是gpu→gpu、交换链 → 渲染队列，确保交换链图像已经不含正在呈现的内容，可以被新渲染覆盖
		std::vector <VkSemaphore> renderFinishedSemaphores;//渲染完成信号量数组,方向是gpu→gpu、渲染队列 → 呈现引擎,确保所有绘制命令执行完毕，图像可以被安全呈现给屏幕
		std::vector <VkFence> inFlightFences;			   //执行中围栏信号量数组,方向是GPU→CPU,渲染队列 → CPU,让 CPU 知道“这一帧的所有工作（包括信号量操作）都已完成”，可以安全复用该帧索引的资源（如命令缓冲、uniform 缓冲）
	};
}

