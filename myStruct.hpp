#pragma once
#include <cstdint>
#include<unordered_set>
#include<optional>
#include<glm/glm.hpp>
#include<array>
namespace doro {
	//队列家族索引结构体
	struct QueueFamilyIndices
	{
		std::optional<uint32_t> graphicsFamily; //图形命令队列索引
		std::optional<uint32_t> presentFamily;  //表面呈现队列索引
		bool isComplete() const { return graphicsFamily.has_value() && presentFamily.has_value(); }//判断值是否合法

		//索引去重,以供逻辑设备创建时使用
		std::unordered_set<uint32_t> getSetQueueFamilies() const {
			std::unordered_set<uint32_t> unique;
			if (graphicsFamily)unique.insert(*graphicsFamily);
			if (presentFamily)unique.insert(*presentFamily);
			return unique;
		}
	};
	//交换链支持详情结构体
	struct SwapChainSupportDetails
	{
		//该结构体中存储了支持的最大/最小图像数量，当前窗口可用的实际分辨率，支持的变换方式以及符合alpha使用模式
		VkSurfaceCapabilitiesKHR capabilities;
		//每一个结构体中存储一份对应的“像素格式+色彩空间”的组合，之后遍历数组选择需要的组合
		std::vector<VkSurfaceFormatKHR> formats;
		//表面支持的呈现模式,VkPresentModeKHR是枚举类型，可能的图像呈现模式有垂直同步等等
		std::vector<VkPresentModeKHR> presentModes;
	};
	//缓冲区创建参数
	struct BufferCreateInfo {
		VkDeviceSize size;                  // 缓冲区大小（字节）
		VkBufferUsageFlags usage;           // 使用场景：VERTEX_BUFFER, INDEX_BUFFER, UNIFORM_BUFFER 等
		VkMemoryPropertyFlags properties;   // 所需内存属性：DEVICE_LOCAL_BIT（GPU本地），或 HOST_VISIBLE | HOST_COHERENT
	};
	//image创建参数
	struct ImageCreateInfo
	{
		uint32_t width = 0;
		uint32_t height = 0;
		VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;
		VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		uint32_t mipLevels = 1;
		VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
		VkMemoryPropertyFlags memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT; 
		VkImageAspectFlags aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
	};
	//采样器创建参数
	struct SamplerCreateInfo {
		VkFilter magFilter = VK_FILTER_LINEAR;
		VkFilter minFilter = VK_FILTER_LINEAR;
		VkSamplerAddressMode addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		VkSamplerAddressMode addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		VkSamplerAddressMode addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		float maxAnisotropy = 1.0f;
		VkBorderColor borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
		VkCompareOp compareOp = VK_COMPARE_OP_NEVER; // 用于深度采样，默认不启用
		VkSamplerMipmapMode mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
		uint32_t mipLevels = 1;
	};
}