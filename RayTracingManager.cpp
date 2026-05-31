#include "RayTracingManager.hpp"
#include "myStruct.hpp"

namespace doro {
	RayTracingManager::RayTracingManager(VkPhysicalDevice phyDevice, VkDevice dev,const std::vector<glm::mat4>& transfor) :
		device(dev),physicalDevice(phyDevice), transforms(transfor){
		
	};
	RayTracingManager::~RayTracingManager() {
		cleanup();
	};
	void RayTracingManager::build(vkCommand& cmd, const std::vector<GPUMesh>& meshes, const std::vector<Material>& sceneMaterials) {
		cleanup();

		for (auto& mesh : meshes) {
			blasEntrys.push_back(buildBlas(mesh,cmd));
		}
		tlasEntry = buildTlas(cmd);
		buildMaterialBuffer(cmd, sceneMaterials);
	};
	void RayTracingManager::updateTLAS(vkCommand& cmd,const std::vector<glm::mat4>& newTransforms) {

		transforms = newTransforms;

		tlasEntry= buildTlas(cmd);
	};
	void RayTracingManager::cleanup() {
		// 1. 销毁 TLAS 句柄
		if (tlasEntry.as != VK_NULL_HANDLE) {
			vkDestroyAccelerationStructureKHR(device, tlasEntry.as, nullptr);
			tlasEntry.as = VK_NULL_HANDLE;
		}
		// 2. 销毁所有 BLAS 句柄
		for (auto& blas : blasEntrys) {
			if (blas.as != VK_NULL_HANDLE) {
				vkDestroyAccelerationStructureKHR(device, blas.as, nullptr);
				blas.as = VK_NULL_HANDLE;
			}
		}
		// 3. 清空容器，智能指针会自动释放缓冲区
		blasEntrys.clear();
	};
	RayTracingManager::RayTracingManager(RayTracingManager&& other) noexcept : physicalDevice(other.physicalDevice), device(other.device), 
		transforms(std::move(other.transforms)), blasEntrys(std::move(other.blasEntrys)),tlasEntry(std::move(other.tlasEntry)) {
		other.physicalDevice = VK_NULL_HANDLE;
		other.device = VK_NULL_HANDLE;
	};
	RayTracingManager& RayTracingManager::operator=(RayTracingManager&& other) noexcept {
		if (this != &other) {
			cleanup();
			physicalDevice = other.physicalDevice;
			device = other.device;
			transforms = std::move(other.transforms);
			blasEntrys = std::move(other.blasEntrys);
			tlasEntry  = std::move(other.tlasEntry);

			other.physicalDevice = VK_NULL_HANDLE;
			other.device = VK_NULL_HANDLE;
		}
		return *this;
	};

	BlasEntry RayTracingManager::buildBlas(const GPUMesh& mesh, vkCommand& command) {
		// 创建几何体描述
		VkAccelerationStructureGeometryTrianglesDataKHR triangles{};
		triangles.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
		triangles.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; 
		triangles.vertexData.deviceAddress = getBufferDeviceAddress(mesh.vertexBuffer->getBuffer());
		triangles.vertexStride = sizeof(Vertex); 
		triangles.maxVertex = mesh.vertexCount - 1;
		triangles.indexType = VK_INDEX_TYPE_UINT32;
		triangles.indexData.deviceAddress = getBufferDeviceAddress(mesh.indexBuffer->getBuffer());

		VkAccelerationStructureGeometryKHR geometry{};
		geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
		geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
		geometry.geometry.triangles = triangles;
		geometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR; //完全不透明标志

		// 查询构建所需大小
		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{};
		buildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
		buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
		buildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		buildInfo.geometryCount = 1;
		buildInfo.pGeometries = &geometry;

		uint32_t primitiveCount = mesh.indexCount / 3; // 三角形数量

		VkAccelerationStructureBuildSizesInfoKHR sizeInfo{};
		sizeInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
		vkGetAccelerationStructureBuildSizesKHR(device,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
			&buildInfo, &primitiveCount, &sizeInfo);

		// 定义构建范围信息
		VkAccelerationStructureBuildRangeInfoKHR buildRangeInfo{};
		buildRangeInfo.primitiveCount = primitiveCount; // 三角形数量
		buildRangeInfo.primitiveOffset = 0;
		buildRangeInfo.firstVertex = 0;
		buildRangeInfo.transformOffset = 0;

		//
		BufferCreateInfo asBufferInfo{};
		asBufferInfo.size = sizeInfo.accelerationStructureSize;
		asBufferInfo.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		asBufferInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		std::unique_ptr<vkBuffer> asBuffer = std::make_unique<vkBuffer>(asBufferInfo,physicalDevice,device);

		BufferCreateInfo scratchBufferInfo{};
		scratchBufferInfo.size = sizeInfo.buildScratchSize;
		scratchBufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		scratchBufferInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		vkBuffer scratchBuffer(scratchBufferInfo, physicalDevice, device);
		VkDeviceAddress scratchAddr = getBufferDeviceAddress(scratchBuffer.getBuffer());

		VkAccelerationStructureCreateInfoKHR asCreateInfo{};
		asCreateInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
		asCreateInfo.buffer = asBuffer->getBuffer();
		asCreateInfo.size = sizeInfo.accelerationStructureSize;
		asCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
		VkAccelerationStructureKHR as;
		vkCreateAccelerationStructureKHR(device, &asCreateInfo, nullptr, &as);

		command.executeImmediate([&](VkCommandBuffer cmd) {
			buildInfo.dstAccelerationStructure = as;
			buildInfo.scratchData.deviceAddress = scratchAddr;
			const VkAccelerationStructureBuildRangeInfoKHR* pBuildRangeInfo = &buildRangeInfo;
			vkCmdBuildAccelerationStructuresKHR(cmd, 1, &buildInfo, &pBuildRangeInfo);
		});

		VkAccelerationStructureDeviceAddressInfoKHR deviceAddress = {
			VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
			nullptr, as
		};

		BlasEntry entry{};
		entry.as = as;
		entry.asBuffer = std::move(asBuffer);
		entry.deviceAddress = vkGetAccelerationStructureDeviceAddressKHR(
			device, &deviceAddress);
		entry.materialIndex = mesh.materialIndex;
		return entry;
	};
	TlasEntry RayTracingManager::buildTlas(vkCommand& command) {
		if (blasEntrys.size() != transforms.size()) {
			throw std::runtime_error("底层加速结构与对应的世界矩阵数量不等");
		}

		std::vector<VkAccelerationStructureInstanceKHR> instances;
		for (size_t i = 0; i < blasEntrys.size(); ++i) {
			VkAccelerationStructureInstanceKHR inst{};
			// VkTransformMatrixKHR 是一个行优先的 3x4 矩阵
			for (int r = 0; r < 3; ++r) {
				for (int c = 0; c < 4; ++c) {
					inst.transform.matrix[r][c] = transforms[i][c][r]; //行列转换
				}	
			}
			inst.instanceCustomIndex = static_cast<uint32_t>(blasEntrys[i].materialIndex);
			inst.mask = 0xFF;
			inst.instanceShaderBindingTableRecordOffset = 0; // 默认使用第一组 Hit Shader
			inst.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
			inst.accelerationStructureReference = blasEntrys[i].deviceAddress;
			instances.push_back(inst);
		}

		std::unique_ptr<vkBuffer> instancesBuffer;
		BufferCreateInfo instancesInfo{};
		instancesInfo.size = instances.size() * sizeof(VkAccelerationStructureInstanceKHR);
		instancesInfo.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		instancesInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

		instancesBuffer = std::make_unique<vkBuffer>(instancesInfo, physicalDevice, device);
		void* mapped = instancesBuffer->map(0, instancesInfo.size);
		memcpy(mapped, instances.data(), instancesInfo.size);
		instancesBuffer->unmap();
		VkDeviceAddress instancesAddr = getBufferDeviceAddress(instancesBuffer->getBuffer());
	
		VkAccelerationStructureGeometryKHR tlasGeo{};
		tlasGeo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
		tlasGeo.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
		tlasGeo.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
		tlasGeo.geometry.instances.arrayOfPointers = VK_FALSE;
		tlasGeo.geometry.instances.data.deviceAddress = instancesAddr;

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{};
		buildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
		buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		buildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		buildInfo.geometryCount = 1;
		buildInfo.pGeometries = &tlasGeo;

		uint32_t instanceCount = static_cast<uint32_t>(instances.size());
		VkAccelerationStructureBuildSizesInfoKHR sizeInfo{};
		sizeInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
		vkGetAccelerationStructureBuildSizesKHR(device,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&buildInfo, &instanceCount, &sizeInfo);
		
		std::unique_ptr<vkBuffer> tlasBuffer;
		BufferCreateInfo tlasInfo{};
		tlasInfo.size = sizeInfo.accelerationStructureSize;
		tlasInfo.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		tlasInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		tlasBuffer = std::make_unique<vkBuffer>(tlasInfo, physicalDevice, device);
	
		BufferCreateInfo scratchBufferInfo{};
		scratchBufferInfo.size = sizeInfo.buildScratchSize;
		scratchBufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		scratchBufferInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		vkBuffer scratchBuffer(scratchBufferInfo, physicalDevice, device);
		VkDeviceAddress scratchAddr = getBufferDeviceAddress(scratchBuffer.getBuffer());
		
		VkAccelerationStructureCreateInfoKHR asCreateInfo{};
		asCreateInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
		asCreateInfo.buffer = tlasBuffer->getBuffer();
		asCreateInfo.size = sizeInfo.accelerationStructureSize;
		asCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;

		VkAccelerationStructureKHR tlas;
		vkCreateAccelerationStructureKHR(device, &asCreateInfo, nullptr, &tlas);

		buildInfo.dstAccelerationStructure = tlas;
		buildInfo.scratchData.deviceAddress = scratchAddr;
		
		// 定义构建范围信息
		VkAccelerationStructureBuildRangeInfoKHR buildRangeInfo{};
		buildRangeInfo.primitiveCount = instanceCount; // 实例数量
		buildRangeInfo.primitiveOffset = 0;
		buildRangeInfo.firstVertex = 0;
		buildRangeInfo.transformOffset = 0;

		command.executeImmediate([&](VkCommandBuffer cmd) {
			const VkAccelerationStructureBuildRangeInfoKHR* pBuildRangeInfo = &buildRangeInfo;
			vkCmdBuildAccelerationStructuresKHR(cmd, 1, &buildInfo, &pBuildRangeInfo);
		});

		VkAccelerationStructureDeviceAddressInfoKHR addrInfo{};
		addrInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
		addrInfo.accelerationStructure = tlas;

		TlasEntry entry{};
		entry.as = tlas;
		entry.buffer = std::move(tlasBuffer);
		entry.deviceAddress = vkGetAccelerationStructureDeviceAddressKHR(device, &addrInfo);

		return entry;
	};
	void RayTracingManager::buildMaterialBuffer(vkCommand& cmd,const std::vector<Material>& sceneMaterials) {
		materials.resize(sceneMaterials.size());
		for (size_t i = 0; i < sceneMaterials.size(); ++i) {
			materials[i].baseColorR = sceneMaterials[i].baseColorFactor.r;
			materials[i].baseColorG = sceneMaterials[i].baseColorFactor.g;
			materials[i].baseColorB = sceneMaterials[i].baseColorFactor.b;
			materials[i].baseColorA = sceneMaterials[i].baseColorFactor.a;
			materials[i].metallicFactor = sceneMaterials[i].metallicFactor;
			materials[i].roughnessFactor = sceneMaterials[i].roughnessFactor;
		}

		// 创建并上传材质缓冲区
		BufferCreateInfo matInfo{};
		matInfo.size = materials.size() * sizeof(GpuMaterial);
		matInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		matInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

		materialBuffer = std::make_unique<vkBuffer>(matInfo, physicalDevice, device);
		materialBuffer->upload(materials.data(), matInfo.size, cmd);
	};
	VkDeviceAddress RayTracingManager::getBufferDeviceAddress(VkBuffer buffer) {
		VkBufferDeviceAddressInfo info{};
		info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
		info.buffer = buffer;
		return vkGetBufferDeviceAddress(device, &info);
	};
}
