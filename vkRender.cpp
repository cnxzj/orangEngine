#include "vkRender.hpp"
#include "LoaderGltf.hpp"
namespace doro {
	vkRender::~vkRender() {
		vkDeviceWaitIdle(vk.getDevice());
	};
	void vkRender::renderInit(SDL_Window* window) {
		sdlwindow = window;
		vk.vkBackendInit(sdlwindow);
		vkCmd.vkCommandInit(vk.getDevice(),vk.getCommandPool(),vk.getGraphicQueue(),vk.getPresentQueue(),vk.getMAX_FRAMES_IN_FLIGHT());

		scene = LoaderGltf::loadFromFile("gltf/DamagedHelmetgltf/DamagedHelmet.gltf");
		std::vector<Scene::Renderable> renderables;
		scene->collectRenderables(renderables);

		gpuManager = std::make_unique<GeometryManager>(vk.getPhysicalDevice(), vk.getDevice());
		gpuManager->uploadScene(*scene, vkCmd);

		std::vector<glm::mat4> transforms;
		for (const auto& r : renderables) {transforms.push_back(r.worldMatrix);}
		rayManager = std::make_unique<RayTracingManager>(vk.getPhysicalDevice(), vk.getDevice(), transforms);
		rayManager->build(vkCmd, gpuManager->getGPUMeshes());

		depthPass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapFormat(), vk.getSwapExtent(),vk.getSwapViews(), vkCmd);
		gbufferPass.init(vk.getDevice(), vk.getPhysicalDevice(), depthPass.getDepthFormat(), vk.getSwapExtent(), depthPass.getDepthImageView());
		lightPass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapExtent(),gbufferPass.getPositionImageView(),
						gbufferPass.getNormalImageView(),gbufferPass.getAlbedoImageView(),gbufferPass.getMaterialImageView());
	};
	void vkRender::draw() {
		VkSurfaceCapabilitiesKHR capabilities;
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.getPhysicalDevice(), vk.getSurface(), &capabilities);
		if (capabilities.currentExtent.width == 0 || capabilities.currentExtent.height == 0) {
			return;
		}

		uint32_t imageIndex;
		VkResult resultNextImage = vk.acquireNextImage(vkCmd.getImageAvailableSemaphore(currFrame), &imageIndex);
		if (resultNextImage == VK_ERROR_OUT_OF_DATE_KHR) {
			recreateSwapchain();
			return;
		}
		else if (resultNextImage != VK_SUCCESS && resultNextImage != VK_SUBOPTIMAL_KHR) {
			throw std::runtime_error("获取下一帧图片索引失败");
		}
		VkCommandBuffer cmd = vkCmd.beginFrame(currFrame);

		// 获取相机或使用默认值
		glm::mat4 view, proj;
		glm::vec4 cameraPos;
		if (scene && !scene->cameras.empty()) {
			const Camera& cam = scene->cameras.front();
			view = glm::lookAt(cam.position, cam.target, cam.up);
			proj = glm::perspective(cam.fovY, cam.aspect, cam.nearZ, cam.farZ);

			cameraPos = glm::vec4(cam.position, 1.0f);
		}
		else {
			// 默认相机：位置 (0, 2, 5)，看向原点，FOV 45°，宽高比从交换链获取
			glm::vec3 pos(0.0f, 2.0f, 5.0f);
			glm::vec3 target(0.0f, 0.0f, 0.0f);
			glm::vec3 up(0.0f, 1.0f, 0.0f);
			view = glm::lookAt(pos, target, up);
			float aspect = static_cast<float>(vk.getSwapExtent().width) / static_cast<float>(vk.getSwapExtent().height);
			proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

			cameraPos = glm::vec4(pos, 1.0f);
		}
		glm::mat4 viewProj = proj * view;
		gbufferPass.updateCamera(view, proj);

		// 光源数据（测试用，后续可抽象）
		glm::vec4 m_lightDirection = glm::vec4(0.5f, 1.0f, 0.3f, 0.0f);
		glm::vec4 m_lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f); // 白色光
		lightPass.updateLightUBO(m_lightDirection, m_lightColor, cameraPos);

		depthPass.record(cmd, imageIndex, gpuManager->getGPUMeshes(), viewProj);
		gbufferPass.record(cmd, currFrame, gpuManager->getGPUMeshes(), view, proj);
		lightPass.record(cmd);

		vkCmd.submitFrame(currFrame);

		VkResult presentResult = vkCmd.presentFrame(currFrame,imageIndex, vk.getSwapChain());
		if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR) {
			recreateSwapchain();
			return;
		}
		else if (presentResult != VK_SUCCESS) {
			throw std::runtime_error("呈现新图像失败");
		}
		currFrame = (currFrame + 1) % vk.getMAX_FRAMES_IN_FLIGHT();
	};
	void vkRender::recreateSwapchain() {
		vkDeviceWaitIdle(vk.getDevice());
		vk.recreateSwapChain(sdlwindow);
	};
}