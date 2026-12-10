#include "logicsim.h"
#include "customblocks.h"
#include "program.h"

int main()
{
	SDL_Init(SDL_INIT_VIDEO);
	int width = 1200, height = 600;
	SDL_Window* window = SDL_CreateWindow("Logic Simulator", width, height, SDL_WINDOW_RESIZABLE);
	SDL_Surface* surface = SDL_GetWindowSurface(window);
	setPixelFormat(surface);

	LogicSim sim;
	int n = 8;

#include "cpuconnections.h"

	sim.recalc();
	sim.buildFastBasicTick();

	int mousex = 0, mousey = 0;
	int oldmousex = 0, oldmousey = 0;
	bool click = false;
	bool oldclick = false;
	
	size_t ticks = 0;
	size_t tps = 30;
	int cappedticks = 1;
	size_t lastTime = SDL_GetTicks();
	size_t deltaTime = 0, scrollDT = 0;
	bool pause = true;
	bool running = true;
	bool left = false, right = false, up = false, down = false;
	float velx = 0, vely = 0;

	bool visableWires = true;

	bool simBuilt = !false;

	// hacky fix for oscillating flip flops at beginning
	// idk how this fixes it
	sim.reset();

	while (running)
	{
		oldmousex = mousex;
		oldmousey = mousey;
		oldclick = click;

		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			switch (event.type)
			{
			case SDL_EVENT_QUIT:
				running = false;
				break;

			case SDL_EVENT_MOUSE_MOTION:
				mousex = event.motion.x;
				mousey = event.motion.y;
				if (abs(mousex - oldmousex) < 2)
					mousex = oldmousex;
				if (abs(mousey - oldmousey) < 2)
					mousey = oldmousey;
				break;

			case SDL_EVENT_KEY_DOWN:
				switch (event.key.scancode)
				{
				case SDL_SCANCODE_DOWN: down = true; break;
				case SDL_SCANCODE_UP: up = true; break;
				case SDL_SCANCODE_LEFT: left = true; break;
				case SDL_SCANCODE_RIGHT: right = true; break;

				case SDL_SCANCODE_LEFTBRACKET: sim.zoom(-1, surface->w, surface->h); break;
				case SDL_SCANCODE_RIGHTBRACKET: sim.zoom(1, surface->w, surface->h); break;

				case SDL_SCANCODE_P: pause = !pause; break;
				case SDL_SCANCODE_RETURN: if (pause) { sim.tick(); ++ticks; } break;

				case SDL_SCANCODE_0: cappedticks = 0; break;
				case SDL_SCANCODE_1: cappedticks = 1; break;
				case SDL_SCANCODE_2: cappedticks = 5; break;
				case SDL_SCANCODE_3: cappedticks = 10; break;
				case SDL_SCANCODE_4: cappedticks = 30; break;
				case SDL_SCANCODE_5: cappedticks = 100; break;

				case SDL_SCANCODE_R: sim.reset(); ticks = 0; break;

				case SDL_SCANCODE_BACKSLASH: visableWires = !visableWires;
					sim.setWireVisability(visableWires); break;
				}
				break;

			case SDL_EVENT_KEY_UP:
				switch (event.key.scancode)
				{
				case SDL_SCANCODE_DOWN: down = false; break;
				case SDL_SCANCODE_UP: up = false; break;
				case SDL_SCANCODE_LEFT: left = false; break;
				case SDL_SCANCODE_RIGHT: right = false; break;
				}
				break;

			case SDL_EVENT_MOUSE_BUTTON_DOWN: click = true; break;
			case SDL_EVENT_MOUSE_BUTTON_UP: click = false; break;

			case SDL_EVENT_WINDOW_RESIZED:
				width = event.window.data1;
				height = event.window.data2;
				surface = SDL_GetWindowSurface(window);
				break;
			}
		}

		if (!simBuilt)
		{
			for (int i = 0; i < 1000 && !simBuilt; ++i)
				simBuilt = sim.sortConnections();

			size_t nowTime = SDL_GetTicks();

			if (surface)
			{
				clearScreen(surface, rgb(0, 0, 0));
				drawTextA(surface, surface->w / 2, surface->h / 2, 0, 0, 2,
					rgb(255, 255, 255), "Building Sim...");


				// animated "..."
				if (nowTime / 200 % 3 == 0)
					drawTextA(surface, surface->w / 2, surface->h / 2, 0, 0, 2,
						rgb(95, 95, 95), "            .  ");
				else if (nowTime / 200 % 3 == 1)
					drawTextA(surface, surface->w / 2, surface->h / 2, 0, 0, 2,
						rgb(95, 95, 95), "             . ");
				else if (nowTime / 200 % 3 == 2)
					drawTextA(surface, surface->w / 2, surface->h / 2, 0, 0, 2,
						rgb(95, 95, 95), "              .");

				drawTextFA(surface, surface->w / 2, surface->h / 2, 0, -5, 1,
					rgb(255, 255, 255), "%5.2f%%", sim.getSortProg());
				drawTextFA(surface, surface->w / 2, surface->h / 2, 0, -8, 1,
					rgb(255, 255, 255), "%llu Blocks", LogicBlock::blockCount);
				drawTextFA(surface, surface->w / 2, surface->h / 2, 0, -11, 1,
					rgb(255, 255, 255), "%llu Wires", sim.getWireCount());
			}

			lastTime = nowTime;
		}
		else
		{
			sim.interact(mousex, mousey, oldmousex, oldmousey, click, oldclick);

			size_t nowTime = SDL_GetTicks();
			deltaTime += nowTime - lastTime;
			scrollDT += nowTime - lastTime;
			while (scrollDT >= 1000 / 60)
			{
				scrollDT -= 1000 / 60;

				velx += (left - right) * 2.f;
				vely += (up - down) * 2.f;
				velx *= 0.8f;
				vely *= 0.8f;
				sim.scroll(velx, vely);
			}
			if (deltaTime >= 1000 / tps)
			{
				deltaTime -= 1000 / tps;
				if (cappedticks == 0)
				{
					if (deltaTime >= 1000 / tps)
						tps = std::max(tps - 1, 1ull);
					else
						++tps;
				}
				else
					tps = cappedticks;

				if (!pause)
				{
					sim.tick();
					++ticks;
				}
			}
			lastTime = nowTime;

			if (surface)
			{
				sim.draw(surface);

				LogicBlock* held = sim.getHeld();
				if (held)
				{
					drawTextFA(surface, surface->w - 1, surface->h - 1, 1, 3, 1, rgb(255, 255, 255), "Held: %s", held->getLabel().data());
					drawTextFA(surface, surface->w - 1, surface->h - 1, 1, 1, 1, rgb(255, 255, 255), "Pos: %.1f, %.1f", held->getRelPos().x, held->getRelPos().y);
				}

				drawTextFA(surface, 0, surface->h - 1, -1, 5, 1, rgb(255, 255, 255), "Blocks: %llu", LogicBlock::blockCount);
				drawTextFA(surface, 0, surface->h - 1, -1, 7, 1, rgb(255, 255, 255), "Wires: %llu", sim.getWireCount());

				drawTextFA(surface, 0, surface->h - 1, -1, 3, 1, rgb(255, 255, 255), "Ticks: %llu", ticks);
				if (pause)
					drawTextA(surface, 0, surface->h - 1, -1, 1, 1, rgb(255, 255, 255), "Paused");
				else
					drawTextFA(surface, 0, surface->h - 1, -1, 1, 1, rgb(255, 255, 255), "TPS: %llu", tps);
			}
		}
		SDL_UpdateWindowSurface(window);
	}
	SDL_DestroyWindow(window);

	SDL_Quit();

	return 0;
}