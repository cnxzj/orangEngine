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

		camManager = std::make_unique<cameraManager>(vk.getPhysicalDevice(), vk.getDevice(),vk.getMAX_FRAMES_IN_FLIGHT());
		if (!scene->cameras.empty()) {
			camManager->init(vk.getSwapExtent(), scene->cameras.front());
		}
		else {
			// 默认相机：位置 (0, 2, 5)，看向原点，FOV 45°，宽高比从交换链获取
			glm::vec3 pos(0.0f, 2.0f, 5.0f);
			glm::vec3 target(0.0f, 0.0f, 0.0f);
			glm::vec3 up(0.0f, 1.0f, 0.0f);
			Camera cam{};
			cam.position = pos;
			cam.target = target;
			cam.up = up;
			camManager->init(vk.getSwapExtent(), cam);
		}


		gpuManager = std::make_unique<GeometryManager>(vk.getPhysicalDevice(), vk.getDevice());
		gpuManager->uploadScene(*scene, vkCmd);

		std::vector<glm::mat4> transforms;
		for (const auto& r : renderables) {transforms.push_back(r.worldMatrix);}
		rayManager = std::make_unique<RayTracingManager>(vk.getPhysicalDevice(), vk.getDevice(), transforms);
		rayManager->build(vkCmd, gpuManager->getGPUMeshes(),scene->materials);

		depthPass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapFormat(), vk.getSwapExtent(),vk.getMAX_FRAMES_IN_FLIGHT(), vk.getMSAASamples(), vk.getSwapViews(), vkCmd);

		gbufferPass.init(vk.getDevice(), vk.getPhysicalDevice(), depthPass.getDepthFormat(), vk.getSwapExtent(), depthPass.getDepthImageViews(),vk.getMAX_FRAMES_IN_FLIGHT(),vkCmd, vk.getMSAASamples());

		lightPass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapExtent(),vk.getMAX_FRAMES_IN_FLIGHT(), gbufferPass.getPositionImageViews(),
						gbufferPass.getNormalImageViews(),gbufferPass.getAlbedoImageViews(),gbufferPass.getMaterialImageViews());

		rayTracingPass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapExtent(), vk.getMAX_FRAMES_IN_FLIGHT(), 
							gbufferPass.getPositionImageViews(),gbufferPass.getNormalImageViews(), gbufferPass.getAlbedoImageViews(), 
							gbufferPass.getMaterialImageViews(), rayManager->getTLAS(), camManager->getBuffers(),rayManager->getMaterialBuffer());
		compositePass.init(vk.getDevice(), vk.getPhysicalDevice(), vk.getSwapExtent(), vk.getSwapFormat(), vk.getMAX_FRAMES_IN_FLIGHT(), vk.getSwapViews(),
			lightPass.getHdrViews(),
			rayTracingPass.getOutputViews(),
			gbufferPass.getEmissiveImageViews());
	};
	void vkRender::draw() {

		VkSurfaceCapabilitiesKHR capabilities;
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.getPhysicalDevice(), vk.getSurface(), &capabilities);
		if (capabilities.currentExtent.width == 0 || capabilities.currentExtent.height == 0) {
			return;
		}

		VkCommandBuffer cmd = vkCmd.beginFrame(currFrame);

		uint32_t imageIndex;
		VkResult resultNextImage = vk.acquireNextImage(vkCmd.getImageAvailableSemaphore(currFrame), &imageIndex);

		if (resultNextImage == VK_ERROR_OUT_OF_DATE_KHR) {
			recreateSwapchain();
			return;
		}
		else if (resultNextImage != VK_SUCCESS && resultNextImage != VK_SUBOPTIMAL_KHR) {
			throw std::runtime_error("获取下一帧图片索引失败");
		}
		
		const Camera& cam = scene->cameras.empty() ? Camera{} : scene->cameras.front();

		// 更新相机管理器
		static glm::vec3 t = {0.0f,0.0f,0.0f};
		static bool is = true;
		if (is) {
			t.r += 0.1f;
			if (t.r > 4)is = !is;
		}
		else {
			t.r -= 0.1f;
			if (t.r < -4)is = !is;
		}
		camManager->update(currFrame, vk.getSwapExtent(), cam.position+t, cam.target, cam.up,
			cam.nearZ, cam.farZ, cam.fovY);

		gbufferPass.updateCamera(currFrame,camManager->getView(currFrame), camManager->getProj(currFrame));
		
		// 光源数据（测试用，后续可抽象）
		glm::vec4 m_lightDirection = glm::vec4(0.5f, 1.0f, 0.5f, 0.0f);
		glm::vec4 m_lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 3.0f); // a=3.0 强度
		lightPass.updateLightUBO(m_lightDirection, m_lightColor, camManager->getCameraPos(currFrame),currFrame);

		glm::mat4 model = glm::mat4(1.0f); // 单位模型矩阵
		glm::mat4 mvp = camManager->getProj(currFrame) * camManager->getView(currFrame) * model;
		
		depthPass.record(cmd, currFrame, gpuManager->getGPUMeshes(), mvp);

		gbufferPass.record(cmd, currFrame, gpuManager->getGPUMeshes(), camManager->getView(currFrame), camManager->getProj(currFrame));

		lightPass.record(cmd, currFrame);

		rayTracingPass.record(cmd, currFrame);

		compositePass.record(cmd, imageIndex,currFrame);

		vkCmd.submitFrame(currFrame,imageIndex);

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

		depthPass.resize(vk.getSwapExtent(), vk.getSwapViews());

		gbufferPass.resize(vk.getSwapExtent(),depthPass.getDepthImageViews(),vk.getMAX_FRAMES_IN_FLIGHT(), vk.getMSAASamples());

		lightPass.resize(vk.getSwapExtent(), vk.getMAX_FRAMES_IN_FLIGHT(), gbufferPass.getPositionImageViews(),
			gbufferPass.getNormalImageViews(), gbufferPass.getAlbedoImageViews(), gbufferPass.getMaterialImageViews());

		rayTracingPass.resize(vk.getSwapExtent(), gbufferPass.getPositionImageViews(), gbufferPass.getNormalImageViews(), gbufferPass.getAlbedoImageViews(),
			gbufferPass.getMaterialImageViews(), rayManager->getTLAS(), camManager->getBuffers(),rayManager->getMaterialBuffer());

		compositePass.resize(vk.getSwapExtent(), vk.getSwapViews(), lightPass.getHdrViews(),
			rayTracingPass.getOutputViews(),
			gbufferPass.getEmissiveImageViews());
	};
}