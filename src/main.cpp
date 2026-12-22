#include "logicsim.h"
#include "customblocks.h"
#include "program.h"
#include "../graphics/bulletinV1_font.h"

int main()
{
	SDL_Init(SDL_INIT_VIDEO);
	int width = 1200, height = 600;
	SDL_Window* window = SDL_CreateWindow("Logic Simulator", width, height, SDL_WINDOW_RESIZABLE);
	SDL_Surface* surface = SDL_GetWindowSurface(window);
	setPixelFormat(surface);

	LogicSim sim;
	int n = 8;
	int regcount = 16;
	int memcount = 128;

	Connector::wireOnColor = rgb(255, 255, 0);
	Connector::wireOffColor = rgb(63, 63, 0);

	LogicBlock::blockBgColor = rgb(31, 31, 31);
	LogicBlock::blockBgOnColor = rgb(127, 127, 127);
	LogicBlock::blockBgOffColor = rgb(23, 23, 23);
	LogicBlock::blockTitleColor = rgb(15, 15, 15);
	LogicBlock::blockInputsColor = rgb(63, 15, 15);
	LogicBlock::blockOutputsColor = rgb(15, 15, 63);
	LogicBlock::blockButtonColor = rgb(95, 95, 95);
	LogicBlock::blockTextColor = rgb(255, 255, 255);
	LogicBlock::blockOutlineColor = rgb(127, 127, 127);
	LogicBlock::blockOutlineHeldColor = rgb(127, 255, 31);

	Uint32 textColor = rgb(255, 255, 255);
	Uint32 warningTextColor = rgb(255, 0, 0);


#include "cpuconnections.h"

	sim.recalc();
	sim.buildFastBasicTick();

	int mousex = 0, mousey = 0;
	int oldmousex = 0, oldmousey = 0;
	bool click = false;
	bool oldclick = false;
	
	size_t ticks = 0;
	int cappedticks = 1;
	size_t tickCounts[10] = { 0 };
	size_t tickCountIndex = 0;

	size_t lastTime = SDL_GetTicks();
	size_t deltaTime = 0, scrollDT = 0;
	bool lagging = false;

	size_t scrollTPS = 60;
	size_t tpsWindow = 10;

	bool pause = true;
	bool running = true;

	bool left = false, right = false, up = false, down = false;
	float velx = 0, vely = 0;

	float scroll = 0.f;
	float scrollVel = 0.f;

	bool visibleWires = true;

	bool paletteVisible = false;
	int paletteWidth = 200;
	bool basicBlocks = true;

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

				case SDL_SCANCODE_LEFTBRACKET: 
					sim.zoom(-1, surface->w, surface->h, mousex, mousey); break;
				case SDL_SCANCODE_RIGHTBRACKET: 
					sim.zoom(1, surface->w, surface->h, mousex, mousey); break;

				case SDL_SCANCODE_P: pause = !pause; break;
				case SDL_SCANCODE_RETURN: if (pause) { sim.tick(); ++ticks; } break;

				case SDL_SCANCODE_0: cappedticks = 0; break;
				case SDL_SCANCODE_1: cappedticks = 1; break;
				case SDL_SCANCODE_2: cappedticks = 5; break;
				case SDL_SCANCODE_3: cappedticks = 10; break;
				case SDL_SCANCODE_4: cappedticks = 30; break;
				case SDL_SCANCODE_5: cappedticks = 100; break;

				case SDL_SCANCODE_R: sim.reset(); ticks = 0; break;

				case SDL_SCANCODE_BACKSLASH: visibleWires = !visibleWires;
					sim.setWireVisability(visibleWires); break;

				case SDL_SCANCODE_TAB: paletteVisible = !paletteVisible; break;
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

			case SDL_EVENT_MOUSE_WHEEL:
				if (paletteVisible && event.wheel.mouse_x >= surface->w - paletteWidth)
					scrollVel += event.wheel.y; break;

			case SDL_EVENT_WINDOW_RESIZED:
				width = event.window.data1;
				height = event.window.data2;
				surface = SDL_GetWindowSurface(window);
				sim.setNeedsRedraw();
				break;
			}
		}

		if (!paletteVisible || mousex < surface->w - paletteWidth)
			sim.interact(mousex, mousey, oldmousex, oldmousey, click, oldclick);
		else
			sim.interact(mousex, mousey, oldmousex, oldmousey, false, false);


		size_t nowTime = SDL_GetTicks();
		deltaTime += nowTime - lastTime;
		scrollDT += nowTime - lastTime;
		while (scrollDT >= 1000 / scrollTPS)
		{
			scrollDT -= 1000 / scrollTPS;

			velx += (left - right) * 2.f;
			vely += (up - down) * 2.f;
			velx *= 0.8f;
			vely *= 0.8f;
			sim.scroll(velx, vely);

			scroll += scrollVel;
			scrollVel *= 0.8f;
			if (scroll > 0)
			{
				scrollVel -= 2.f;
				if (scroll + scrollVel < 0)
				{
					scroll = 0;
					scrollVel = 0;
				}
			}
		}

		if (cappedticks == 0)
		{
			if (deltaTime >= 1000 / tpsWindow)
			{
				tickCountIndex = (tickCountIndex + 1) % tpsWindow;
				tickCounts[tickCountIndex] = 0;
				deltaTime -= 1000 / tpsWindow;
			}
			++tickCounts[tickCountIndex];
			if (!pause)
			{
				sim.tick();
				++ticks;
			}
		}
		else if (deltaTime >= 1000 / cappedticks)
		{
			deltaTime -= 1000 / cappedticks;
			lagging = (deltaTime >= 1000 / cappedticks);

			if (!pause)
			{
				sim.tick();
				++ticks;
			}
		}
		lastTime = nowTime;

		if (paletteVisible && click && !oldclick)
		{
			int palx = surface->w - paletteWidth;
			if (mousex >= palx)
			{
				int basicx = palx + 10;
				int basicy = 10;
				int basicw = 65;
				int basich = 20;
				if (mousex >= basicx && mousex <= basicx + basicw &&
					mousey >= basicy && mousey <= basicy + basich)
				{
					basicBlocks = true;
					scroll = 0;
				}
				int compoundx = palx + 10 + 85;
				int compoundy = 10;
				int compoundw = 100;
				int compoundh = 20;
				if (mousex >= compoundx && mousex <= compoundx + compoundw &&
					mousey >= compoundy && mousey <= compoundy + compoundh)
				{
					basicBlocks = false;
					scroll = 0;
				}
			}
		}

		if (surface)
		{
			sim.draw(surface, pause);

			if (paletteVisible)
			{
				int spacing = 10;
				int palx = surface->w - paletteWidth;

				drawRect(surface, palx, 0, paletteWidth, surface->h, LogicBlock::blockBgOffColor);
				drawRect(surface, palx, 0, 2, surface->h, LogicBlock::blockOutlineColor);

				int blockx = palx + spacing;
				int blocky = spacing * 4 + scroll * 5.f;

				// scrolling library
				int start = basicBlocks ? 0 : BuiltInBlocks::Max + 1;
				int end = basicBlocks ? BuiltInBlocks::Max : LogicBlock::templs.size();
				for (int i = start; i < end; ++i)
				{
					LogicTemplate& tmpl = LogicBlock::templs[i];

					if (blocky >= surface->h)
						break;

					Uint32 textw = 0;
					Uint32 texth = 0;
					getTextSize(tmpl.name.data(), 1, &textw, &texth);
					int blockw = textw + font_w * 2;
					int blockh = texth + font_h * 
						std::max(tmpl.input.size(), tmpl.output.size());
					drawRect(surface, blockx, blocky, blockw, font_h, LogicBlock::blockTitleColor);
					drawRect(surface, blockx, blocky + font_h, blockw, blockh, LogicBlock::blockBgColor);
					drawText(surface, blockx + font_w, blocky, 1, LogicBlock::blockTextColor, tmpl.name.data());
					for (int ii = 0; ii < tmpl.input.size(); ++ii)
						drawCircleA(surface, blockx, blocky + (ii + 1) * font_h, -1, -1, font_w / 2, Connector::wireOffColor);
					for (int ii = 0; ii < tmpl.output.size(); ++ii)
						drawCircleA(surface, blockx + blockw - font_w, blocky + (ii + 1) * font_h, -1, -1, font_w / 2, Connector::wireOffColor);
					drawRectOut(surface, blockx, blocky, blockw, blockh, 1, LogicBlock::blockOutlineColor);

					blocky += blockh + spacing;
				}

				// basic / compound buttons
				drawRect(surface, palx, 0, paletteWidth, 40, LogicBlock::blockBgColor);
				drawText(surface, palx + 13, 13, 1, LogicBlock::blockTextColor, "Basic");
				drawText(surface, palx + 13 + 85, 13, 1, LogicBlock::blockTextColor, "Compound");
				drawRectOut(surface, palx + 10 - 1, 10 - 1, 65 + 2, 20 + 2, 2,
					basicBlocks ? LogicBlock::blockOutlineHeldColor : LogicBlock::blockOutlineColor);
				drawRectOut(surface, palx + 10 + 85 - 1, 10 - 1, 100 + 2, 20 + 2, 2,
					!basicBlocks ? LogicBlock::blockOutlineHeldColor : LogicBlock::blockOutlineColor);
			}

			LogicBlock* held = sim.getHeld();
			if (held)
			{
				drawTextFA(surface, surface->w - 1, surface->h - 1, 1, 3, 1, textColor, "Held: %s", held->getLabel().data());
				drawTextFA(surface, surface->w - 1, surface->h - 1, 1, 1, 1, textColor, "Pos: %.1f, %.1f", held->getRelPos().x, held->getRelPos().y);
			}

			drawTextFA(surface, 0, surface->h - 1, -1, 5, 1, textColor, "Blocks: %llu", LogicBlock::blockCount);
			drawTextFA(surface, 0, surface->h - 1, -1, 7, 1, textColor, "Wires: %llu", sim.getWireCount());
			drawTextFA(surface, 0, surface->h - 1, -1, 9, 1, textColor, "Vis Wires: %llu", sim.getVisWireCount());

			drawTextFA(surface, 0, surface->h - 1, -1, 3, 1, textColor, "Ticks: %llu", ticks);
			if (pause)
				drawTextA(surface, 0, surface->h - 1, -1, 1, 1, textColor, "Paused");
			else
			{
				if (cappedticks == 0)
				{
					size_t tps = 0;
					for (int i = 0; i < tpsWindow; ++i)
						if (tickCountIndex != i)
							tps += tickCounts[i];
					drawTextFA(surface, 0, surface->h - 1, -1, 1, 1, textColor, "TPS: %llu", tps);
				}
				else
				{
					drawTextFA(surface, 0, surface->h - 1, -1, 1, 1, 
						lagging ? warningTextColor : textColor, "TPS: %llu", cappedticks);
				}
			}

			SDL_UpdateWindowSurface(window);
			if (pause)
				SDL_Delay(10);
		}
		else
			SDL_Delay(50);
	}
	SDL_DestroyWindow(window);

	SDL_Quit();

	return 0;
}