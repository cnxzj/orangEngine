#pragma once
#include<vulkan\vulkan.hpp>

#include "myStruct.hpp"
namespace doro {
	class vkSampler
	{
	public:
        vkSampler(const SamplerCreateInfo& info, VkDevice device);
        ~vkSampler();

        vkSampler(const vkSampler&) = delete;
        vkSampler& operator=(const vkSampler&) = delete;
        vkSampler(vkSampler&& other) noexcept;
        vkSampler& operator=(vkSampler&& other) noexcept;

        VkSampler getSampler() const { return sampler; }
    private:
        VkDevice device = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
	};
}

