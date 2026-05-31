#include "sdlSystem.hpp"
#include<iostream>
namespace doro {
	sdlSystem::~sdlSystem() {
		sdl_clean();
	};
	void sdlSystem::sdl_init() {
		if (SDL_Init(SDL_INIT_VIDEO) < 0) {
			SDL_Log("SDL_Init Ê§°Ü,´íÎóÂë: %s", SDL_GetError());
			throw std::runtime_error("SDL_Init Ê§°Ü");
		};

		int imageFlags = IMG_INIT_JPG | IMG_INIT_PNG;
		if ((IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG) & imageFlags) != imageFlags) {
			SDL_Log("IMG_Init Ê§°Ü,´íÎóÂë: %s", IMG_GetError());
			throw std::runtime_error("IMG_Init Ê§°Ü");
		};

		SDL_StopTextInput();
		SDL_GL_SetSwapInterval(1);
	}
	
	void sdlSystem::sdl_InitWindow(std::string title, uint32_t width, uint32_t height) {
		window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN);
		if (!window) {
			SDL_Log("SDL_CreateWindow Ê§°Ü,´íÎóÂë: %s", SDL_GetError());
			throw std::runtime_error("SDL_CreateWindow Ê§°Ü");
		}
	};

	void sdlSystem::windowEvent(SDL_Event& event, bool& flag) {
		switch (event.type) {
		case SDL_KEYDOWN:
			switch (event.key.keysym.sym) {
			case SDLK_ESCAPE: flag = false; break;
			case SDLK_SPACE: std::cout << "¿Õ¸ñ°´ÏÂ" << '\n';
				break;
			case SDLK_k:std::cout << "k°´ÏÂ" << '\n'; sdl_SetWindowSize(1080, 800); break;
			}
			break;
		case SDL_MOUSEBUTTONDOWN:break;
		default:std::cout << "";
		}
	};

	void sdlSystem::sdl_SetWindowSize(uint32_t width, uint32_t height) {
		SDL_SetWindowSize(window, width, height);
	};

	void sdlSystem::sdl_clean() {
		if (window) {
			SDL_DestroyWindow(window);
			window = nullptr;
		}
		IMG_Quit();
		SDL_Quit();
	};
}
