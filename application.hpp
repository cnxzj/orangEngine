#pragma once
#include "sdlSystem.hpp"
#include "vkRender.hpp"
namespace doro {
	class application
	{
	public:
		application() = default;
		~application() = default;

		bool init();
		void run();
	private:
		sdlSystem sdl;
		vkRender render;
		bool Runing = false;
		SDL_Event event{};
	};
}

