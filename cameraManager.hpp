#pragma once
#include<volk.h>
#include "sceneStruct.hpp"
#include "vkBuffer.hpp"
namespace doro {
	class cameraManager
	{
	public:
		cameraManager(VkPhysicalDevice physicalDevice, VkDevice device, int MAX_FRAMES_IN_FLIGHT);
		~cameraManager();

		void init(VkExtent2D extent, const Camera& cam);
		void update(uint32_t index,VkExtent2D extent,glm::vec3 pos, glm::vec3 target, glm::vec3 up,float nearz, float farz, float fovY);
		VkBuffer getBuffer(uint32_t idx) const { return cameraBuffers[idx]->getBuffer(); }
		std::vector<VkBuffer> getBuffers() const { 
			std::vector<VkBuffer> cameraBuffer;
			cameraBuffer.reserve(MAX_FRAMES_IN_FLIGHT);
			for (uint32_t i = 0; i < static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); i++) {
				cameraBuffer.emplace_back(cameraBuffers[i]->getBuffer());
			}
			return cameraBuffer; 
		}
		glm::mat4 getView(uint32_t index) const { return views[index]; }
		glm::mat4 getProj(uint32_t index) const { return projs[index]; }
		glm::vec4 getCameraPos(uint32_t index) const {return cameraPos[index];}
		void cleanup();
	private:
		void createCamBuffer();
	private:
		VkDevice device{};
		VkPhysicalDevice physicalDevice{};

		std::vector <Camera> cameras{};
		std::vector <glm::mat4> views{};
		std::vector <glm::mat4> projs{};
		std::vector <glm::vec4> cameraPos{};

		int MAX_FRAMES_IN_FLIGHT = 1;
		std::vector<std::unique_ptr<vkBuffer>> cameraBuffers{};
	};
}

