#pragma once
#include<vector>
#include<string>
#include<fstream>
#include <stdexcept>
namespace doro {
	inline std::vector<uint32_t> readfile(const std::string& path) {
		std::ifstream file{ path,std::ios::ate | std::ios::binary };
		if (!file.is_open()) {
			throw std::runtime_error("该文件打开失败: " + path);
		}
		size_t file_size = static_cast<size_t>(file.tellg());
		if (file_size % sizeof(uint32_t) != 0)
			throw std::runtime_error("着色器文件大小不是4字节倍数");
		
		std::vector<uint32_t> buffer(file_size/sizeof(uint32_t));

		file.seekg(0);
		file.read(reinterpret_cast<char*>(buffer.data()), file_size);
		file.close();
		return buffer;
	}
}