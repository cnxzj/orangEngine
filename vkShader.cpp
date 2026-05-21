#include "vkShader.hpp"
namespace doro {
    vkShader vkShader::fromFile(const std::string& path, VkDevice device) {
        std::vector<uint32_t> code = readfile(path);
        return vkShader(code,device);
    };
    //从内存读取spv的字节码文件
    vkShader vkShader::fromBinary(const std::vector<uint32_t>& code, VkDevice device) {
        return vkShader(code, device);
    };
    vkShader::~vkShader() {
        if (module != VK_NULL_HANDLE) {
            vkDestroyShaderModule(device, module, nullptr);
        }
    };
    vkShader::vkShader(vkShader&& other) noexcept
        : device(other.device), module(other.module) {
        other.module = VK_NULL_HANDLE;
    }
    vkShader& vkShader::operator=(vkShader&& other) noexcept {
        if (this != &other) {
            if (module) vkDestroyShaderModule(device, module, nullptr);
            device = other.device;
            module = other.module;
            other.module = VK_NULL_HANDLE;
        }
        return *this;
    }

    vkShader::vkShader(const std::vector<uint32_t>& code, VkDevice dev) {
        device = dev;
        VkShaderModuleCreateInfo createShaderInfo{};
        createShaderInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createShaderInfo.codeSize = code.size() * sizeof(uint32_t);
        createShaderInfo.pCode = code.data();

        if (vkCreateShaderModule(device, &createShaderInfo, nullptr, &module) != VK_SUCCESS) {
            throw std::runtime_error("创建着色器模块失败");
        }
    }
}