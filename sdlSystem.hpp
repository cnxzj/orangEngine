#pragma once
#define SDL_MAIN_HANDLED
#include<SDL.h>
#include<SDL_image.h>
#include<SDL_vulkan.h>
#include <utility>
#include<string>

namespace doro {
	class sdlSystem
	{
	public:
		sdlSystem() = default;
		~sdlSystem();
		void sdl_init();
		void sdl_InitWindow(std::string title,uint32_t width,uint32_t height);
		void windowEvent(SDL_Event& event, bool& flag);
		void sdl_SetWindowSize(uint32_t width, uint32_t height);
		void sdl_clean();

		SDL_Window* getWindow() { return window; }
	private:
		SDL_Window* window = nullptr;
		uint32_t width = 800;
		uint32_t height = 600;
		std::string title = "ÎÒµÄ´°¿Ú";
	};
}

