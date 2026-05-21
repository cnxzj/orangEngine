#pragma once
#include<SDL.h>
#include<SDL_vulkan.h>
#include<vector>
#include<vulkan\vulkan.hpp>
#include<iostream>

#include "myStruct.hpp"
namespace doro {
	class vkBackend
	{
	public :
		vkBackend() = default;
		~vkBackend();
		//vulkan底层初始化总调度
		void vkBackendInit(SDL_Window* sdlwindow);
		//交换链重建
		void recreateSwapChain(SDL_Window* sdlwindow);
		//获取下一帧图片索引
		VkResult acquireNextImage(VkSemaphore imageAvailableSemaphore,uint32_t* pImageIndex);

		VkDevice getDevice() const { return logicalDevice; };
		VkPhysicalDevice getPhysicalDevice() const { return physicalDevice; };
		VkCommandPool getCommandPool() const { return commandPool; };
		VkQueue getGraphicQueue() const { return graphicsQueue; };
		VkQueue getPresentQueue() const { return presentQueue; };
		VkSurfaceKHR getSurface() const { return surface; };
		VkFormat getSwapFormat() const { return swapChainImageFormat; };
		VkExtent2D getSwapExtent() const { return swapChainExtent; };
		VkSwapchainKHR getSwapChain() const { return swapChain; };
		std::vector<VkImageView> getSwapViews() const { return swapChainImageViews; }
		VkSampleCountFlagBits getMSAASamples() const { return msaaSamples; }
		int getMAX_FRAMES_IN_FLIGHT() const { return MAX_FRAMES_IN_FLIGHT; };
	private:
		//核心函数
		//初始化vulkan实例
		void initVulkanInstance(SDL_Window* sdlwindow);
		//创建窗口表面，建立vulkan与sdl窗口的链接
		void initSurface(SDL_Window* sdlwindow);
		//创建物理设备,遍历可用的物理设备,选择使用其中一块进行工作，并保留其详细信息
		void initPhysicalDevice();
		//创建逻辑设备
		void initLogicalDevice();
		//创建命令缓冲池
		void createCommandPool();
		//创建交换链
		void createSwapChain(SDL_Window* sdlwindow);
		//创建交换链视图
		void createSwapChainImageViews();
		
	private:
		//辅助函数
		//检查显卡驱动及vulkan sdk是否支持启用validationLayers层
		bool checkValidationLayersSupport(std::vector<const char*> validationLayers);
		//查询物理设备支持的最大多重采样数量
		VkSampleCountFlagBits getMaxUsableSampleCount(VkPhysicalDevice physicalDevice);
		//在物理设备中查找所需队列家族,若成功返回一个QueueFamilyIndices，记录所需队列族在驱动中的索引
		QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
		//查询物理设备对交换链的支持属性
		SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
		//选择交换链像素格式
		VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);
		//选择交换链显示模式
		VkPresentModeKHR chooseSwapSurfacePresentModes(const std::vector<VkPresentModeKHR>& presentModes);
		//选择交换链分辨率
		VkExtent2D chooseSwapSurfaceExtent(const VkSurfaceCapabilitiesKHR& capabilities, SDL_Window* sdlwindow);
		//交换链资源清理函数，由于交换链与窗口表面属性强相关，每当窗口发生缩放变化或图像格式变化(少见但仍有)时都要进行重建,
		// 在重建之前要进行一系列清理工作，将这些工作封装会是非常不错的选择
		void cleanupSwapChain();
		//创建图像视图
		VkImageView createImageView(VkImage image, VkFormat format, uint32_t mipLevels, VkImageAspectFlags aspectFlags);
		
	private:
		//全局资源
		VkInstance instance{};								//vulkan实例
		VkSurfaceKHR surface{};								//窗口表面
		
		VkPhysicalDevice physicalDevice{};					//选中的物理设备句柄
		VkPhysicalDeviceProperties propertie{};				//选中的物理设备详细信息
		VkDevice logicalDevice{};							//逻辑设备句柄
		VkSwapchainKHR swapChain;							//交换链句柄
		std::vector<VkImageView> swapChainImageViews;		//交换链图像视图数组，用于创建帧缓冲区时指定渲染目标的格式与维度
		VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_1_BIT;	//多重采样数量，默认为1
		QueueFamilyIndices queueindice{};					//结构体将存储所需队列族在物理设备驱动中的索引
		VkCommandPool commandPool{};						//命令池句柄，用于为各种缓冲区分配内存
		

		const std::vector<const char*> deviceExtensions = {
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
		VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
		VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME
		};//逻辑设备扩展队列

		VkQueue graphicsQueue;						//图形命令队列句柄
		VkQueue presentQueue;						//呈现命令队列句柄
		int MAX_FRAMES_IN_FLIGHT = 2;				//最大同时飞行的帧，这是很直观的翻译，理解为交换链会同时处理多少帧图片，默认为2，交换链创建时重新初始化
		std::vector<VkImage> swapChainImages;		//交换链中飞行帧图像句柄
		VkFormat swapChainImageFormat;				//交换链中定义的最终图像格式
		VkExtent2D swapChainExtent;					//交换链中定义的最终分辨率

		};
}

