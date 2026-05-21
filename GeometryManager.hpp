#pragma once
#include <vulkan/vulkan.h>
#include "vkCommand.hpp"
#include"Scene.hpp"

namespace doro {
	class GeometryManager
	{
	public:
		GeometryManager(VkPhysicalDevice physicalDevice, VkDevice device);
		~GeometryManager() = default;

		// Ω˚÷πøΩ±¥£¨‘ –Ì“∆∂Ø
		GeometryManager(const GeometryManager&) = delete;
		GeometryManager& operator=(const GeometryManager&) = delete;
		GeometryManager(GeometryManager&& other) noexcept;
		GeometryManager& operator=(GeometryManager&& other) noexcept;

		void uploadScene(const Scene& scene, vkCommand& command);
		const std::vector<GPUMesh>& getGPUMeshes() const { return gpuMeshes; }

		void clean();
	private:
		VkPhysicalDevice phyDevice{};
		VkDevice device{};
		std::vector<GPUMesh> gpuMeshes;
	};
}

