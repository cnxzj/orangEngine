#include "vkBackend.hpp"
#include<iostream>
#include<algorithm>
namespace doro {
	vkBackend::~vkBackend() {
		vkDeviceWaitIdle(logicalDevice);
		cleanupSwapChain();
		vkDestroyCommandPool(logicalDevice, commandPool, nullptr);
		vkDestroyDevice(logicalDevice, nullptr);
		vkDestroySurfaceKHR(instance, surface, nullptr);
		vkDestroyInstance(instance, nullptr);
	};
	void vkBackend::vkBackendInit(SDL_Window* sdlwindow) {
		initVulkanInstance(sdlwindow);
		initSurface(sdlwindow);
		initPhysicalDevice();
		initLogicalDevice();
		createCommandPool();
		createSwapChain(sdlwindow);
		createSwapChainImageViews();
	};

	void vkBackend::initVulkanInstance(SDL_Window* sdlwindow) {
		VkResult result = volkInitialize();  // 这会从加载器获取 vkGetInstanceProcAddr
		if (result != VK_SUCCESS) {
			throw std::runtime_error("未找到vulkan运行时的库");
		}
		//定义要启用的层
		const std::vector<const char*> validationLayers = {
			"VK_LAYER_KHRONOS_validation" //标准验证层
		};
		if (!checkValidationLayersSupport(validationLayers)) {
			throw std::runtime_error("vulkan中层级未匹配");
		};
		//VkApplicationInfo结构体用于向vulkan驱动传递应用程序的基本信息
		VkApplicationInfo appInfo{};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "myVulkan";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 4, 3);
		appInfo.pEngineName = "no_engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 4, 3);
		appInfo.apiVersion = VK_API_VERSION_1_4;

		//获取SDL窗口所需的vulkan实例扩展
		uint32_t extensionCount = 0;
		SDL_Vulkan_GetInstanceExtensions(sdlwindow, &extensionCount, nullptr);
		std::vector<const char*> extensions(extensionCount);
		SDL_Vulkan_GetInstanceExtensions(sdlwindow, &extensionCount, extensions.data());


		//VkInstanceCreateInfo结构体用于配置并创建vulkan实例，链接vulkan驱动与应用程序，
		// 应用程序所有需求都需要挂载到该结构体后，再实例化vulkan
		VkInstanceCreateInfo createinfo{};
		createinfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createinfo.pApplicationInfo = &appInfo;
		createinfo.enabledExtensionCount = extensionCount;
		createinfo.ppEnabledExtensionNames = extensions.data();
		createinfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
		createinfo.ppEnabledLayerNames = validationLayers.data();

		//实例化函数，VkResult保存实例化结果，instance为最终实例化对象，声明定义在hpp头文件中
		VkResult instanceResult = vkCreateInstance(&createinfo, nullptr, &instance);
		if (instanceResult != VK_SUCCESS) {
			switch (instanceResult)
			{
			case VK_ERROR_INCOMPATIBLE_DRIVER:
				std::cout << "驱动不适配" << '\n'; break;
			case VK_ERROR_EXTENSION_NOT_PRESENT:
				std::cout << "扩展不可用" << '\n'; break;
			default:
				std::cout << "未知错误" << '\n';
				break;
			}
			throw std::runtime_error("vulkan实例化失败");
		}
		
		// 然后加载所有实例相关的函数指针
		volkLoadInstance(instance);
		std::cout << "vulkan实例化成功" << '\n';
	}
	void vkBackend::initSurface(SDL_Window* sdlwindow) {
		if (!SDL_Vulkan_CreateSurface(sdlwindow, instance, &surface)) {
			throw std::runtime_error( "窗口表面创建失败");
		}
		else {
			std::cout << "窗口表面创建成功" << '\n';
		}
	}
	void vkBackend::initPhysicalDevice() {
		std::vector<VkPhysicalDevice> physicalDevices;//所有可用物理设备
		std::vector<VkPhysicalDeviceProperties> properties;//物理设备详细信息
		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
		if (deviceCount <= 0) {
			throw std::runtime_error("未找到物理设备");
		}
		physicalDevices.resize(deviceCount);
		vkEnumeratePhysicalDevices(instance, &deviceCount, physicalDevices.data());
		std::cout << "物理设备数量: " << deviceCount << '\n';
		for (const auto& device : physicalDevices) {
			VkPhysicalDeviceProperties props;
			vkGetPhysicalDeviceProperties(device, &props);
			properties.push_back(props);
			std::cout << "设备名称: " << props.deviceName << '\n';
		}
		physicalDevice = physicalDevices[0];
		propertie = properties[0];
		msaaSamples = getMaxUsableSampleCount(physicalDevice);
		queueindice = findQueueFamilies(physicalDevice);
		if (!queueindice.isComplete()) {
			throw std::runtime_error("物理设备缺少图形队列族或呈现队列族");
		}
		else {
			std::cout << "获取图形队列族编号成功  编号:" << queueindice.graphicsFamily.value() << '\n';
			std::cout << "获取呈现队列族编号成功  编号:" << queueindice.presentFamily.value() << '\n';
		}
	};
	void vkBackend::initLogicalDevice() {
		std::vector< VkDeviceQueueCreateInfo> queueCreateInfos;
		std::unordered_set<uint32_t> setQueueFamilies = queueindice.getSetQueueFamilies();

		float queuePriority = 1.0f;
		for (uint32_t queueFamily : setQueueFamilies) {
			VkDeviceQueueCreateInfo queueCreateInfo{};
			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = queueFamily;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriority;
			queueCreateInfos.push_back(queueCreateInfo);
		}

		VkPhysicalDeviceFeatures deviceFeatures{};
		deviceFeatures.samplerAnisotropy = VK_TRUE;

		//开启缓冲设备地址可访问
		VkPhysicalDeviceBufferDeviceAddressFeatures bufferAddFeatures{};
		bufferAddFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
		bufferAddFeatures.bufferDeviceAddress = VK_TRUE;
		//开启光线追踪管线功能
		VkPhysicalDeviceRayTracingPipelineFeaturesKHR rtPipelineFeatures{};
		rtPipelineFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;
		rtPipelineFeatures.rayTracingPipeline = VK_TRUE;
		//开启加速结构
		VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeatures{};
		asFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
		asFeatures.accelerationStructure = VK_TRUE;

		bufferAddFeatures.pNext = &rtPipelineFeatures;
		rtPipelineFeatures.pNext = &asFeatures;

		VkDeviceCreateInfo createLogcalDeviceInfo{};
		createLogcalDeviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		createLogcalDeviceInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		createLogcalDeviceInfo.pQueueCreateInfos = queueCreateInfos.data();
		createLogcalDeviceInfo.pEnabledFeatures = &deviceFeatures;

		createLogcalDeviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
		createLogcalDeviceInfo.ppEnabledExtensionNames = deviceExtensions.data();

		//将光线追踪功能挂载到设备中
		createLogcalDeviceInfo.pNext = &bufferAddFeatures;

		VkResult logcalResult{};
		logcalResult = vkCreateDevice(physicalDevice, &createLogcalDeviceInfo, nullptr, &logicalDevice);
		if (logcalResult == VK_SUCCESS) { std::cout << "逻辑设备初始化成功" << '\n'; }
		vkGetDeviceQueue(logicalDevice, queueindice.graphicsFamily.value(), 0, &graphicsQueue);
		vkGetDeviceQueue(logicalDevice, queueindice.presentFamily.value(), 0, &presentQueue);

		volkLoadDevice(logicalDevice);
	};
	void vkBackend::createCommandPool() {
		QueueFamilyIndices queueFamileIndices = findQueueFamilies(physicalDevice);
		VkCommandPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex = queueFamileIndices.graphicsFamily.value();
		if (vkCreateCommandPool(logicalDevice, &poolInfo, nullptr, &commandPool) != VK_SUCCESS) {
			throw std::runtime_error("命令池创建失败");
		}
		else {
			std::cout << "命令池创建成功" << '\n';
		}
	};
	void vkBackend::createSwapChain(SDL_Window* sdlwindow) {
		SwapChainSupportDetails swapChainSupport = querySwapChainSupport(physicalDevice);
		VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
		VkPresentModeKHR presentMode = chooseSwapSurfacePresentModes(swapChainSupport.presentModes);
		VkExtent2D extent = chooseSwapSurfaceExtent(swapChainSupport.capabilities,sdlwindow);

		uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
		if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount) {
			imageCount = swapChainSupport.capabilities.maxImageCount;
		}

		MAX_FRAMES_IN_FLIGHT = imageCount;

		VkSwapchainCreateInfoKHR createSwapInfo{};
		createSwapInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createSwapInfo.surface = surface;
		createSwapInfo.minImageCount = imageCount;
		createSwapInfo.imageFormat = surfaceFormat.format;
		createSwapInfo.imageColorSpace = surfaceFormat.colorSpace;
		createSwapInfo.imageExtent = extent;
		createSwapInfo.imageArrayLayers = 1;
		createSwapInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		QueueFamilyIndices indices = findQueueFamilies(physicalDevice);
		uint32_t queueFamilyIndices[] = { indices.graphicsFamily.value(),indices.presentFamily.value() };
		if (indices.graphicsFamily.value() != indices.presentFamily.value()) {
			createSwapInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			createSwapInfo.queueFamilyIndexCount = 2;
			createSwapInfo.pQueueFamilyIndices = queueFamilyIndices;
		}
		else {
			createSwapInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			createSwapInfo.queueFamilyIndexCount = 0;
			createSwapInfo.pQueueFamilyIndices = nullptr;
		}

		createSwapInfo.preTransform = swapChainSupport.capabilities.currentTransform;
		createSwapInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		createSwapInfo.presentMode = presentMode;
		createSwapInfo.clipped = VK_TRUE;
		createSwapInfo.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(logicalDevice, &createSwapInfo, nullptr, &swapChain) != VK_SUCCESS) {
			throw std::runtime_error("交换链创建失败");
		}
		std::cout << "交换链创建成功" << '\n';

		vkGetSwapchainImagesKHR(logicalDevice, swapChain, &imageCount, nullptr);
		swapChainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(logicalDevice, swapChain, &imageCount, swapChainImages.data());
		swapChainImageFormat = surfaceFormat.format;
		swapChainExtent = extent;
	};
	void vkBackend::createSwapChainImageViews() {
		swapChainImageViews.resize(swapChainImages.size());
		for (size_t i = 0; i < swapChainImageViews.size(); i++) {
			swapChainImageViews[i] = createImageView(swapChainImages[i], swapChainImageFormat, 1, VK_IMAGE_ASPECT_COLOR_BIT);
		}
		std::cout << "图像视图数组创建成功" << '\n';
	};
	
	void vkBackend::recreateSwapChain(SDL_Window* sdlwindow) {
		vkDeviceWaitIdle(logicalDevice);
		cleanupSwapChain();

		createSwapChain(sdlwindow);
		createSwapChainImageViews();
	};
	VkResult vkBackend::acquireNextImage(VkSemaphore imageAvailableSemaphore, uint32_t* pImageIndex) {
		VkResult resultNextImage = vkAcquireNextImageKHR(logicalDevice, swapChain, UINT64_MAX, imageAvailableSemaphore, VK_NULL_HANDLE, pImageIndex);
		return resultNextImage;
	};
	bool vkBackend::checkValidationLayersSupport(std::vector<const char*> validationLayers) {
		uint32_t layerCount;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
		std::vector<VkLayerProperties> avilableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, avilableLayers.data());
		for (const char* layerName : validationLayers) {
			bool layerFound = false;
			for (const auto& layerProperties : avilableLayers) {
				if (strcmp(layerName, layerProperties.layerName) == 0) {
					layerFound = true;
					break;
				}
			}
			if (!layerFound) { std::cerr << layerName << "层不支持" << '\n'; return false; }
		}
		std::cout << "层校验完成，所有层均可支持" << '\n';
		return true;
	};
	VkSampleCountFlagBits vkBackend::getMaxUsableSampleCount(VkPhysicalDevice physicalDevice) {
		VkPhysicalDeviceProperties physicalDeviceProperties;
		vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

		VkSampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
		if (counts & VK_SAMPLE_COUNT_64_BIT) { return VK_SAMPLE_COUNT_64_BIT; }
		if (counts & VK_SAMPLE_COUNT_32_BIT) { return VK_SAMPLE_COUNT_32_BIT; }
		if (counts & VK_SAMPLE_COUNT_16_BIT) { return VK_SAMPLE_COUNT_16_BIT; }
		if (counts & VK_SAMPLE_COUNT_8_BIT) { return VK_SAMPLE_COUNT_8_BIT; }
		if (counts & VK_SAMPLE_COUNT_4_BIT) { return VK_SAMPLE_COUNT_4_BIT; }
		if (counts & VK_SAMPLE_COUNT_2_BIT) { return VK_SAMPLE_COUNT_2_BIT; }

		return VK_SAMPLE_COUNT_1_BIT;
	};
	QueueFamilyIndices vkBackend::findQueueFamilies(VkPhysicalDevice device) {
		QueueFamilyIndices indices;
		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());
		int i = 0;
		for (const auto& queueFm : queueFamilies) {
			VkBool32 flag = false;
			vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &flag);
			if (flag)indices.presentFamily = i;
			if (queueFm.queueFlags & VK_QUEUE_GRAPHICS_BIT) { indices.graphicsFamily = i; }
			if (flag && (queueFm.queueFlags & VK_QUEUE_GRAPHICS_BIT))break;
			i++;
		}
		return indices;
	}
	SwapChainSupportDetails vkBackend::querySwapChainSupport(VkPhysicalDevice device) {
		SwapChainSupportDetails details;

		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

		uint32_t formatCount;
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
		if (formatCount != 0) {
			details.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
		}

		uint32_t presentModeCount;
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

		if (presentModeCount != 0) {
			details.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
		}
		return details;
	};
	VkSurfaceFormatKHR vkBackend::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
		for (const auto& it : formats) {
			if (it.format == VK_FORMAT_B8G8R8A8_SRGB && it.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return it;
			}
		}
		return formats[0];
	};
	VkPresentModeKHR vkBackend::chooseSwapSurfacePresentModes(const std::vector<VkPresentModeKHR>& presentModes) {
		for (const auto& availablePresentMode : presentModes) {
			if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
				return availablePresentMode;
			}
		}
		return VK_PRESENT_MODE_FIFO_KHR;
	};
	VkExtent2D vkBackend::chooseSwapSurfaceExtent(const VkSurfaceCapabilitiesKHR& capabilities, SDL_Window* sdlwindow) {
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
			return capabilities.currentExtent;
		}
		else {
			int width, height;
			SDL_Vulkan_GetDrawableSize(sdlwindow, &width, &height);
			VkExtent2D actualExtent = {
				static_cast<uint32_t>(width),
				static_cast<uint32_t>(height)
			};
			actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
			actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

			return actualExtent;
		}
	};
	void vkBackend::cleanupSwapChain() {
		for (auto imageview : swapChainImageViews) {
			vkDestroyImageView(logicalDevice, imageview, nullptr);
		}
		vkDestroySwapchainKHR(logicalDevice, swapChain, nullptr);
	};
	VkImageView vkBackend::createImageView(VkImage image, VkFormat format, uint32_t mipLevels, VkImageAspectFlags aspectFlags) {
		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = image;
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = format;
		viewInfo.subresourceRange.aspectMask = aspectFlags;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = mipLevels;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		VkImageView imageView;
		if (vkCreateImageView(logicalDevice, &viewInfo, nullptr, &imageView) != VK_SUCCESS) {
			throw std::runtime_error("创建图像视图失败");
		}
		return imageView;
	};
	
	
}