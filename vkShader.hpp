#pragma once
#include <vulkan/vulkan.h>
#include<iostream>
#include<vector>
#include<string>

#include"fileSystem.hpp"
namespace doro {
	class vkShader
	{
    public:
        //从磁盘读取spv文件
        static vkShader fromFile(const std::string& path, VkDevice dev);
        //从内存读取spv的字节码文件
        static vkShader fromBinary(const std::vector<uint32_t>& code, VkDevice device);

        ~vkShader();

        vkShader(const vkShader&) = delete;
        vkShader& operator=(const vkShader&) = delete;

        vkShader(vkShader&& other) noexcept;
        vkShader& operator=(vkShader&& other) noexcept;

        VkShaderModule getModule() const { return module; }

    private:
        // 私有构造函数，由静态工厂方法调用
        vkShader(const std::vector<uint32_t>& code, VkDevice device);

        VkDevice device = VK_NULL_HANDLE;
        VkShaderModule module = VK_NULL_HANDLE;
	};
}

