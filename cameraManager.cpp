#include "cameraManager.hpp"

namespace doro {
	cameraManager::cameraManager(VkPhysicalDevice physDevice, VkDevice dev,int max_frames_in_flight) 
		: device(dev),physicalDevice(physDevice),MAX_FRAMES_IN_FLIGHT(max_frames_in_flight) {
	
	};
	cameraManager::~cameraManager() {
		cleanup();
	};
	void cameraManager::init(VkExtent2D extent, const Camera& cam) {
		cameras.resize(MAX_FRAMES_IN_FLIGHT);
		views.resize(MAX_FRAMES_IN_FLIGHT);
		projs.resize(MAX_FRAMES_IN_FLIGHT);
		cameraPos.resize(MAX_FRAMES_IN_FLIGHT);

		createCamBuffer();
		for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			update(i,extent,cam.position, cam.target, cam.up, cam.nearZ, cam.farZ, cam.fovY);
		}
	};
	
	void cameraManager::update(uint32_t index, VkExtent2D extent, glm::vec3 position, glm::vec3 target, glm::vec3 up, float nearz, float farz, float fovY){
		cameras[index].position = position;
		cameras[index].target = target;
		cameras[index].up = up;
		cameras[index].nearZ = nearz;
		cameras[index].farZ = farz;
		cameras[index].fovY = fovY;
		cameras[index].aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);

		views[index] = cameras[index].getViewMatrix();
		projs[index] = cameras[index].getProjectionMatrix();

		// 正确反向 Z 修改（不要使用 *= -1.0f）
		float c = projs[index][2][2]; // 原始值，例如 -1.001
		float d = projs[index][3][2]; // 原始值，例如 -0.1001

		projs[index][2][2] = -1.0f - c;   // 新 c' = -1 - c = 0.001
		projs[index][3][2] = -d;          // 新 d' = -d = 0.1001

		cameraPos[index] = glm::vec4(cameras[index].position, 1.0f);

		std::vector<char> data(sizeof(glm::mat4) * 2 + sizeof(glm::vec4));
		memcpy(data.data(), &views[index], sizeof(glm::mat4));
		memcpy(data.data() + sizeof(glm::mat4), &projs[index], sizeof(glm::mat4));
		memcpy(data.data() + sizeof(glm::mat4) * 2, &cameraPos[index], sizeof(glm::vec4));

		void* camdata = cameraBuffers[index]->map(0, sizeof(glm::mat4) * 2 + sizeof(glm::vec4));
		memcpy(camdata, data.data(), sizeof(glm::mat4) * 2 + sizeof(glm::vec4));
		cameraBuffers[index]->unmap();
	};
	void cameraManager::cleanup() {
		for (uint32_t i = 0; i < cameraBuffers.size(); i++) {
			cameraBuffers[i].reset();
		};
		cameraBuffers.clear();
	};
	void cameraManager::createCamBuffer() {
		cameraBuffers.resize(MAX_FRAMES_IN_FLIGHT);

		for (uint32_t i = 0; i < cameraBuffers.size(); i++) {
			BufferCreateInfo camInfo{};
			camInfo.size = sizeof(glm::mat4) * 2 + sizeof(glm::vec4);
			camInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
			camInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

			cameraBuffers[i] = std::make_unique<vkBuffer>(camInfo, physicalDevice, device);
		}
	};
}
