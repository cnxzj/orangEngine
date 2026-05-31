#include "application.hpp"
#include "myStruct.hpp"

#include<iostream>
namespace doro {
	bool application::init() {
		try
		{
			sdl.sdl_init();
			sdl.sdl_InitWindow(u8"ÎÒµÄ´°¿Ú",800,600);

			render.renderInit(sdl.getWindow());

			Runing = true;
			return true;
		}
		catch (const std::exception& e)
		{
			std::cerr << e.what() << '\n';
			return false;
		}
	};
	void application::run() {
		while (Runing) {
			int w, h;
			SDL_GetWindowSize(sdl.getWindow(), &w, &h);
			if (w == 0 || h == 0)continue;
			SDL_Delay(60);
			try {
				while (SDL_PollEvent(&event)) {
					sdl.windowEvent(event, Runing);
				}
				render.draw();
			}
			catch (const std::exception& e) {
				std::cerr << e.what() << '\n';
				return;
			}
		}
	};
}