#include "vkSampler.hpp"
#include <stdexcept>
namespace doro {
	vkSampler::vkSampler(const SamplerCreateInfo& info, VkDevice dev):device(dev) {
		VkSamplerCreateInfo samplerInfo{};
		samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		samplerInfo.magFilter = info.magFilter;
		samplerInfo.minFilter = info.minFilter;
		samplerInfo.addressModeU = info.addressModeU;
		samplerInfo.addressModeV = info.addressModeV;
		samplerInfo.addressModeW = info.addressModeW;

		samplerInfo.anisotropyEnable = info.maxAnisotropy > 1.0f ? VK_TRUE : VK_FALSE;;
		samplerInfo.maxAnisotropy = info.maxAnisotropy;
		samplerInfo.borderColor = info.borderColor;

		samplerInfo.unnormalizedCoordinates = VK_FALSE;

		samplerInfo.compareEnable = (info.compareOp != VK_COMPARE_OP_NEVER) ? VK_TRUE : VK_FALSE;
		samplerInfo.compareOp = info.compareOp;

		samplerInfo.mipmapMode = info.mipmapMode;
		samplerInfo.mipLodBias = 0.0f;
		samplerInfo.minLod = 0.0f;
		samplerInfo.maxLod = static_cast<float>(info.mipLevels - 1);
		if (vkCreateSampler(device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS) {
			throw std::runtime_error("创建纹理采样器失败");
		}
	};
	vkSampler::~vkSampler() {
		if (sampler != VK_NULL_HANDLE) {
			vkDestroySampler(device, sampler, nullptr);
		}
	};
	vkSampler::vkSampler(vkSampler&& other) noexcept : device(other.device), sampler(other.sampler) {
		other.sampler = VK_NULL_HANDLE;
	}
	vkSampler& vkSampler::operator=(vkSampler&& other) noexcept {
		if (this != &other) {
			if (sampler) vkDestroySampler(device, sampler, nullptr);
			device = other.device;
			sampler = other.sampler;
			other.sampler = VK_NULL_HANDLE;
		}
		return *this;
	};
}