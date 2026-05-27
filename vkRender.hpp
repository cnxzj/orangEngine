#pragma once
#include<iostream>

#include "vkBackend.hpp"
#include "vkCommand.hpp"
#include "Scene.hpp"
#include "cameraManager.hpp"
#include"GeometryManager.hpp"
#include"RayTracingManager.hpp"
#include"DepthPass.hpp"
#include"GBufferPass.hpp"
#include"LightPass.hpp"
#include"RayTracingPass.hpp"
#include"CompositePass.hpp"
namespace doro {
	class vkRender
	{
	public:
		vkRender() = default;
		~vkRender();
		void renderInit(SDL_Window* sdlwindow);
		void draw();
	private :
		void recreateSwapchain();
	private:
		SDL_Window* sdlwindow = nullptr;
		vkBackend vk;
		vkCommand vkCmd;
		std::unique_ptr<Scene> scene;
		std::unique_ptr<cameraManager> camManager;
		std::unique_ptr<GeometryManager> gpuManager;
		std::unique_ptr<RayTracingManager> rayManager;

		uint32_t currFrame = 0;

		DepthPass depthPass;
		GBufferPass gbufferPass;
		LightPass lightPass;
		RayTracingPass rayTracingPass;
		CompositePass compositePass;
	};
}

