#include "GeometryManager.hpp"
#include "vkBuffer.hpp"
namespace doro {
	GeometryManager::GeometryManager(VkPhysicalDevice physicalDevice, VkDevice dev):phyDevice(physicalDevice),device(dev) {
	
	};

	GeometryManager::GeometryManager(GeometryManager&& other) noexcept : phyDevice(other.phyDevice), device(other.device) ,gpuMeshes(std::move(other.gpuMeshes)){
		other.phyDevice = VK_NULL_HANDLE;
		other.device = VK_NULL_HANDLE;
	};
    GeometryManager& GeometryManager::operator=(GeometryManager&& other) noexcept {
        if (this != &other) {
            clean();
            phyDevice = other.phyDevice;
            device = other.device;
            gpuMeshes = std::move(other.gpuMeshes);
            other.phyDevice = VK_NULL_HANDLE;
            other.device = VK_NULL_HANDLE;
        }
        return *this;
    }

    void GeometryManager::uploadScene(const Scene& scene, vkCommand& command) {
        clean();
        for (const auto& meshData : scene.meshes) {
            GPUMesh gpuMesh{};
            gpuMesh.vertexCount = static_cast<uint32_t>(meshData.vertices.size());
            gpuMesh.indexCount = static_cast<uint32_t>(meshData.indices.size());
            gpuMesh.materialIndex = meshData.materialIndex;

            //¶¥µã»º³å
            BufferCreateInfo vtxInfo{};
            vtxInfo.size = meshData.vertices.size() * sizeof(Vertex);
            vtxInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT| VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
            vtxInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

            auto vbo = std::make_unique<vkBuffer>(vtxInfo, phyDevice, device);
            vbo->upload(meshData.vertices.data(), vtxInfo.size, command);
            
            //Ë÷Òý»º³å
            BufferCreateInfo idxInfo{};
            idxInfo.size = meshData.indices.size() * sizeof(uint32_t);
            idxInfo.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT| VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
            idxInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

            auto ibo = std::make_unique<vkBuffer>(idxInfo, phyDevice, device);
            ibo->upload(meshData.indices.data(), idxInfo.size, command);

            gpuMesh.vertexBuffer = std::move(vbo);
            gpuMesh.indexBuffer = std::move(ibo);
            gpuMeshes.push_back(std::move(gpuMesh));
        }
    };

    void GeometryManager::clean() {
        gpuMeshes.clear();
    };
}