#pragma once
#include"SceneStruct.hpp"
#include<volk.h>
namespace doro {
	class RayTracingManager
	{
	public:
		RayTracingManager(VkPhysicalDevice physicalDevice, VkDevice device, const std::vector<glm::mat4>& transfor);
		~RayTracingManager();

		void build(vkCommand& cmd, const std::vector<GPUMesh>& meshes, const std::vector<Material>& sceneMaterials);
		void updateTLAS(vkCommand& cmd,const std::vector<glm::mat4>& newTransforms);

		void cleanup();

		VkAccelerationStructureKHR getTLAS() const { return tlasEntry.as; };      // 返回句柄，用于描述符更新
		VkBuffer getMaterialBuffer() const { return materialBuffer->getBuffer(); }
		VkDeviceAddress getTLASDeviceAddress() const { return tlasEntry.deviceAddress; };    // 返回地址，用于描述符更新
		VkDeviceAddress getMaterialBufferAddress() { return getBufferDeviceAddress(materialBuffer->getBuffer());}
		// 禁止拷贝，允许移动
		RayTracingManager(const RayTracingManager&) = delete;
		RayTracingManager& operator=(const RayTracingManager&) = delete;
		RayTracingManager(RayTracingManager&& other) noexcept;
		RayTracingManager& operator=(RayTracingManager&& other) noexcept;
	private:
		BlasEntry buildBlas(const GPUMesh& mesh, vkCommand& command);
		TlasEntry buildTlas(vkCommand& command);
		void buildMaterialBuffer(vkCommand& command,const std::vector<Material>& sceneMaterials);
	private:
		VkDeviceAddress getBufferDeviceAddress(VkBuffer buffer);
	private:
		VkDevice device{};
		VkPhysicalDevice physicalDevice{};

		std::vector<BlasEntry> blasEntrys{};

		TlasEntry tlasEntry{};

		std::vector<glm::mat4> transforms{};

		std::unique_ptr<vkBuffer> materialBuffer{};
		std::vector<GpuMaterial> materials{};
	};
}

