#include "vkBuffer.hpp"
namespace doro {
	vkBuffer::vkBuffer(const BufferCreateInfo& info, VkPhysicalDevice physicaldevice, VkDevice Device):device(Device),physicalDevice(physicaldevice), size(info.size), properties(info.properties) {
		VkBufferCreateInfo bufferInfo{};
		bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bufferInfo.size = size;
		bufferInfo.usage = info.usage;
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		if (vkCreateBuffer(device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
			throw std::runtime_error("创建缓冲区失败");
		}
		allocateMemory(physicalDevice,bufferInfo);
	};
	vkBuffer::~vkBuffer() {
		if (mappedData != nullptr) {
			vkUnmapMemory(device, memory);
		}
		if (buffer != VK_NULL_HANDLE) {
			vkDestroyBuffer(device, buffer, nullptr);
		}
		if (memory != VK_NULL_HANDLE) {
			vkFreeMemory(device, memory, nullptr);
		}
	};
	vkBuffer::vkBuffer(vkBuffer&& other) noexcept
		: device(other.device), buffer(other.buffer), memory(other.memory),
		size(other.size), properties(other.properties), mappedData(other.mappedData)
	{
		other.buffer = VK_NULL_HANDLE;
		other.memory = VK_NULL_HANDLE;
		other.mappedData = nullptr;
	}

	vkBuffer& vkBuffer::operator=(vkBuffer&& other) noexcept
	{
		if (this != &other) {
			// 释放当前资源
			if (mappedData) vkUnmapMemory(device, memory);
			if (buffer) vkDestroyBuffer(device, buffer, nullptr);
			if (memory) vkFreeMemory(device, memory, nullptr);

			// 接管对方资源
			device = other.device;
			buffer = other.buffer;
			memory = other.memory;
			size = other.size;
			properties = other.properties;
			mappedData = other.mappedData;

			other.buffer = VK_NULL_HANDLE;
			other.memory = VK_NULL_HANDLE;
			other.mappedData = nullptr;
		}
		return *this;
	}

	uint32_t vkBuffer::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);
		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
			if (typeFilter & (1 << i) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)return i;
		}
		throw std::runtime_error("未找到缓冲区所需类型内存");
	};
	void vkBuffer::allocateMemory(VkPhysicalDevice physicalDevice, VkBufferCreateInfo& info) {
		VkMemoryRequirements memRequirements;
		vkGetBufferMemoryRequirements(device, buffer, &memRequirements);
		VkMemoryAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocInfo.allocationSize = memRequirements.size;
		allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

		// 如果缓冲区需要设备地址，必须在分配时显式指定
		VkMemoryAllocateFlagsInfo flagsInfo{};
		if (info.usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
			flagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
			flagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
			allocInfo.pNext = &flagsInfo;
		}

		if (vkAllocateMemory(device, &allocInfo, nullptr, &memory) != VK_SUCCESS) {
			throw std::runtime_error("缓冲区内存分配失败");
		}
		vkBindBufferMemory(device, buffer, memory, 0);
	};
	void vkBuffer::upload(const void* data, VkDeviceSize dataSize, vkCommand& command){
		VkBufferCreateInfo stagingInfo{};
		stagingInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		stagingInfo.size = dataSize;
		stagingInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
		stagingInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VkBuffer stagingBuffer;
		vkCreateBuffer(device, &stagingInfo, nullptr, &stagingBuffer);
		VkMemoryRequirements stagingMemReqs;
		vkGetBufferMemoryRequirements(device, stagingBuffer, &stagingMemReqs);

		VkMemoryAllocateInfo stagingAlloc{};
		stagingAlloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		stagingAlloc.allocationSize = stagingMemReqs.size;
		stagingAlloc.memoryTypeIndex = findMemoryType(
			stagingMemReqs.memoryTypeBits,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);

		VkDeviceMemory stagingMemory;
		vkAllocateMemory(device, &stagingAlloc, nullptr, &stagingMemory);
		vkBindBufferMemory(device, stagingBuffer, stagingMemory, 0);

		void* mapped;
		vkMapMemory(device, stagingMemory, 0, dataSize, 0, &mapped);
		memcpy(mapped, data, dataSize);
		vkUnmapMemory(device, stagingMemory);

		command.executeImmediate([&](VkCommandBuffer cmd) {
			VkBufferCopy copyRegion{};
			copyRegion.srcOffset = 0;
			copyRegion.dstOffset = 0;
			copyRegion.size = dataSize;
			vkCmdCopyBuffer(cmd, stagingBuffer, buffer, 1, &copyRegion);
		});
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingMemory, nullptr);
	};
	void* vkBuffer::map(VkDeviceSize offset, VkDeviceSize size) {
		if (!(properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
			throw std::runtime_error("缓冲区内存不可映射");
		}
		if (mappedData == nullptr) {
			vkMapMemory(device, memory, offset, size, 0, &mappedData);
		}
		return mappedData;
	};
	void vkBuffer::unmap() {
		if (mappedData) {
			vkUnmapMemory(device, memory);
			mappedData = nullptr;
		}
	};
}