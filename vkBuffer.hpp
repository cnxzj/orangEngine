#pragma once
#include <volk.h>
#include <functional>
#include<iostream>
#include "myStruct.hpp"

#include"vkCommand.hpp"
namespace doro {
	class vkBuffer
	{
	public:
		vkBuffer(const BufferCreateInfo& info, VkPhysicalDevice physicalDevice, VkDevice device);
		~vkBuffer();

		//将临时缓冲区数据从cpu拷贝到gpu以供使用
		void upload(const void* data, VkDeviceSize dataSize, vkCommand& command);
		//映射与解映射，对于每帧都要更改且内存类型为HOST_VISIBLE_BIT的缓冲区数据,可以直接返回映射指针进行拷贝而无需提交命令队列处理
		void* map(VkDeviceSize offset, VkDeviceSize size);
		void unmap();

		VkBuffer getBuffer() const { return buffer; }
		VkDeviceSize getSize() const { return size; }
		// 禁止拷贝
		vkBuffer(const vkBuffer&) = delete;
		vkBuffer& operator=(const vkBuffer&) = delete;
		// 允许移动
		vkBuffer(vkBuffer&& other) noexcept;
		vkBuffer& operator=(vkBuffer&& other) noexcept;
	private:
		//用于查找内存类型的辅助函数，在缓冲区分配内存时调用
		uint32_t findMemoryType(uint32_t typeFilter,VkMemoryPropertyFlags properties);
		// 分配并绑定设备内存
		void allocateMemory(VkPhysicalDevice physicalDevice, VkBufferCreateInfo& info);
	private:
		VkDevice device{};						 //逻辑设备
		VkPhysicalDevice physicalDevice{};		 //物理设备
		VkBuffer buffer = VK_NULL_HANDLE;		 //缓冲对象
		VkDeviceMemory memory = VK_NULL_HANDLE;  //显存
		VkDeviceSize size{};					 //申请的总大小
		VkMemoryPropertyFlags properties{};		 //内存属性（用于判断是否可映射等）
		void* mappedData = nullptr;				 //若已映射，记录映射地址
	};
}

