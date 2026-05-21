#pragma once
#include <vulkan/vulkan.h>
#include <functional>
#include<iostream>
#include "myStruct.hpp"

#include"vkCommand.hpp"
#include"vkBuffer.hpp"
namespace doro {
	class vkImage
	{
	public:
		vkImage(const ImageCreateInfo& info, VkPhysicalDevice physicalDevice, VkDevice device);
		~vkImage();
		void upload(const void* pixelData, VkDeviceSize dataSize, vkCommand& command);

		// 获取句柄
		VkImage getImage() const { return Image; }
		VkImageView getView() const { return ImageView; }
		VkExtent2D getExtent() const { return { width, height }; }
		VkFormat getFormat() const { return format; }

		// 禁止拷贝
		vkImage(const vkImage&) = delete;
		vkImage& operator=(const vkImage&) = delete;
		// 允许移动
		vkImage(vkImage&& other) noexcept;
		vkImage& operator=(vkImage&& other) noexcept;
	private:
		//用于查找内存类型的辅助函数，在分配内存时调用
		static uint32_t findMemoryType(uint32_t typeFilter, VkPhysicalDevice physicalDevice, VkMemoryPropertyFlags properties);
		// 分配并绑定设备内存
		void allocateMemory();
		//处理图像布局转换
		void transitionImageLayout(VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t mipLevels,VkCommandBuffer cmd);
		//将staging缓冲区数据复制到vkimage
		void copyBufferToImage(VkBuffer buffer, uint32_t width, uint32_t height, VkCommandBuffer cmd);
		//生成mipmap
		void generateMipmaps(VkFormat imageFormat, int32_t texWidth, int32_t texHight, uint32_t mipLevels, VkCommandBuffer cmd);
		//创建图像视图
		void createImageView();
	private:
		VkDevice device{};						 //逻辑设备
		VkPhysicalDevice physicalDevice{};		 //物理设备
		VkImage Image{};						 //图像对象句柄，该对象保存了图像的具体数据，同时方便vulkan读取像素颜色
		VkDeviceMemory ImageMemory{};			 //图像内存句柄
		VkImageView ImageView{};				 //图像视图
		VkFormat format{};						 //图像数据格式
		uint32_t width = 0, height = 0;			 //图像尺寸
		uint32_t mipLevels = 1;					 //生成mipmap层级
		VkMemoryPropertyFlags memoryProperties{};//图像内存类型
		VkImageAspectFlags aspectFlags{};		 //图像数据切面
	};
}

