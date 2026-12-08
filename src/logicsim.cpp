#include "logicsim.h"
#include "../graphics/bulletinV1_font.h"
#include "../graphics/graphics.h"

LogicSim::LogicSim()
{ 
	std::vector<LogicBlock> temp;
	temp.reserve(BuiltInBlocks::Max);
	temp.push_back(LogicBlockAnd);
	temp.push_back(LogicBlockOr);
	temp.push_back(LogicBlockNor);
	temp.push_back(LogicBlockNand);
	temp.push_back(LogicBlockXnor);
	temp.push_back(LogicBlockXor);
	temp.push_back(LogicBlockNot);
	temp.push_back(LogicBlockDelay);
	temp.push_back(LogicBlockOn);
	temp.push_back(LogicBlockOff);
	temp.push_back(LogicBlockToggle);
	temp.push_back(LogicBlockButton);
	temp.push_back(LogicBlockLED);

	LogicBlock::blockCount = 0;
	board = LogicBlock("", "", "Board");
	board.setExpand(true);

	if (scale)
	{
		fontw = font_w * scale;
		fonth = font_h * scale;
	}
	else
	{
		fontw = font_w / 2;
		fonth = font_h / 2;
	}
	LogicBlock::setFontSize(fontw, fonth, scale, (scale ? 2 * scale : 1));
}

LogicBlock& LogicSim::getBoard()
{
	return board;
}

void LogicSim::recalc()
{
	board.recalc(scrollx, scrolly, true);
	needsRecalc = false;
}

void LogicSim::connect(LogicBlock& a, const std::string& aIndex, LogicBlock& b,
	const std::string& bIndex, bool aIn, bool bIn)
{
	if (isArray(aIndex) && getArrayNumber(aIndex) == -1 &&
		isArray(bIndex) && getArrayNumber(bIndex) == -1)
	{
		for (int i = 0; ; ++i)
		{
			std::string newAIndex = arrayToStr(arrayToName(aIndex), i);
			std::string newBIndex = arrayToStr(arrayToName(bIndex), i);
			if (a.getConnectionIndex(newAIndex, aIn) == -1 ||
				b.getConnectionIndex(newBIndex, bIn) == -1)
				break;
	
			if (!aIn && bIn)
				connections.push_back(Connector(&a, newAIndex, &b, newBIndex, outin));
			else if (aIn && bIn)
				connectionsIn.push_back(Connector(&a, newAIndex, &b, newBIndex, inin));
			else if (!aIn && !bIn)
				connectionsOut.push_back(Connector(&a, newAIndex, &b, newBIndex, outout));
			else
				connectionsInOut.push_back(Connector(&a, newAIndex, &b, newBIndex, inout));
			++wireCount;
		}
	}
	else
	{
		if (!aIn && bIn)
			connections.push_back(Connector(&a, aIndex, &b, bIndex, outin));
		else if (aIn && bIn)
			connectionsIn.push_back(Connector(&a, aIndex, &b, bIndex, inin));
		else if (!aIn && !bIn)
			connectionsOut.push_back(Connector(&a, aIndex, &b, bIndex, outout));
		else
			connectionsInOut.push_back(Connector(&a, aIndex, &b, bIndex, inout));

		++wireCount;
	}
}

bool LogicSim::sortConnections()
{
	if (!sortingIn && !sortingOut)
	{
		sortProg = 0;
		if (connectionsIn.size())
			sortingIn = true;
		if (connectionsOut.size())
			sortingOut = true;
	}

	if (sortingIn)
	{
		if (connectionsIn.size())
		{
			if (tempSortVec.size() == 0)
				tempSortVec.reserve(connectionsIn.size());

			bool found = false;
			for (size_t i = 0; i < connectionsIn.size() - 1; ++i)
			{
				if (connectionsIn.back().a == connectionsIn[i].b &&
					connectionsIn.back().aIndex == connectionsIn[i].bIndex)
				{
					std::swap(connectionsIn.back(), connectionsIn[i]);
					found = true;
					break;
				}
			}
			if (!found)
			{
				++sortProg;
				tempSortVec.push_back(connectionsIn.back());
				connectionsIn.pop_back();
			}
		}
		else
		{
			connectionsIn = tempSortVec;
			tempSortVec.clear();
			sortingIn = false;
			if (!sortingOut)
				return true;
		}
	}
	else if (sortingOut)
	{
		if (connectionsOut.size())
		{
			if (tempSortVec.size() == 0)
				tempSortVec.reserve(connectionsOut.size());

			bool found = false;
			for (size_t i = 0; i < connectionsOut.size() - 1; ++i)
			{
				if (connectionsOut.back().a == connectionsOut[i].b &&
					connectionsOut.back().aIndex == connectionsOut[i].bIndex)
				{
					std::swap(connectionsOut.back(), connectionsOut[i]);
					found = true;
					break;
				}
			}
			if (!found)
			{
				++sortProg;
				tempSortVec.push_back(connectionsOut.back());
				connectionsOut.pop_back();
			}
		}
		else
		{
			connectionsOut = tempSortVec;
			tempSortVec.clear();
			sortingOut = false;
			return true;
		}
	}
	return false;
}

float LogicSim::getSortProg()
{
	return 100.f * (float)sortProg / 
		(connectionsIn.size() + connectionsOut.size() + tempSortVec.size());
}

void LogicSim::buildFastBasicTick()
{
	fastBasicTick.reserve(LogicBlock::blockCount);
	board.buildFastBasicTick(fastBasicTick);
	fastBasicTick.shrink_to_fit();
}

LogicBlock& LogicSim::add(const LogicBlock& block)
{
	return board.add(block);
}

void LogicSim::tick()
{
	board.resetWrittenTo();

	for (auto& c : connections)
		c.tick();

	for (auto& c : connectionsIn)
		c.tick();

	if (fastBasicTick.size())
		for (auto& b : fastBasicTick)
			b->tick();
	else
		board.tick();

	for (auto& c : connectionsInOut)
		c.tick();

	for (auto& c : connectionsOut)
		c.tick();
}

void LogicSim::interact(int mousex, int mousey, int oldmousex, int oldmousey, bool click, bool oldclick)
{
	bool found = false;
	bool expanded = false;
	if (click)
		board.interact(mousex, mousey, oldmousex, oldmousey, click, oldclick, found, &held, expanded);
	if (found || expanded || needsRecalc)
	{
		needsRedraw = true;
		recalc();
	}
	else
		held = NULL;
}

void LogicSim::draw(SDL_Surface* surface)
{
	static int lastx = 0;
	static int lasty = 0;

	if (rendered == NULL)
		rendered = SDL_CreateSurface(surface->w, surface->h, surface->format);
	else if (rendered->w != surface->w || rendered->h != surface->h)
	{
		SDL_DestroySurface(rendered);
		rendered = SDL_CreateSurface(surface->w, surface->h, surface->format);
		needsRedraw = true;
	}

	// if moving, dont bother creating reusable render
	if (scrollx == lastx && scrolly == lasty) 
	{
		if (rendered)
		{
			if (needsRedraw)
			{
				// LEDS and buttons need special redraw to show glow
				clearScreen(rendered, rgb(0, 0, 0));
				needsRedraw = false;
				board.draw(rendered, held);

				for (auto& c : connections)
					c.draw(rendered, -1, visibleWires);

				for (auto& c : connectionsIn)
					c.draw(rendered, -1, visibleWires);

				for (auto& c : connectionsOut)
					c.draw(rendered, -1, visibleWires);
			}
			memcpy(surface->pixels, rendered->pixels,
				surface->w * surface->h * sizeof(Uint32));
		}
	}
	else
	{
		if (needsRedraw)
		{
			// LEDS and buttons need special redraw to show glow
			clearScreen(surface, rgb(0, 0, 0));
			needsRedraw = false;
			board.draw(surface, held);

			for (auto& c : connections)
				c.draw(surface, -1, visibleWires);

			for (auto& c : connectionsIn)
				c.draw(surface, -1, visibleWires);

			for (auto& c : connectionsOut)
				c.draw(surface, -1, visibleWires);
		}
	}

	for (auto& c : connections)
		c.draw(surface, 1, visibleWires);

	for (auto& c : connectionsIn)
		c.draw(surface, 1, visibleWires);

	for (auto& c : connectionsOut)
		c.draw(surface, 1, visibleWires);

	lastx = scrollx;
	lasty = scrolly;
}

void LogicSim::setZoom(int scale, int screenw, int screenh)
{
	if (scale >= 0)
	{
		// find coords on board in the center of the screen
		float centerx = screenw / 2 - scrollx;
		float centery = screenh / 2 - scrolly;
		float scaleDiff = (scale ? scale : 0.5f) / (float)(this->scale ? this->scale : 0.5f);
		float cxf = centerx / (float)board.getSize().x;
		float cyf = centery / (float)board.getSize().y;
		scrollx -= centerx;
		scrolly -= centery;
		scrollx *= scaleDiff;
		scrolly *= scaleDiff;

		// f(2)   = -0.50
		// f(1)   = +0.00
		// f(0.5) = +0.25
		// slope = -0.5x + 0.5
		float screenmul = -0.5 * scaleDiff + 0.5;
		scrollx += cxf * board.getSize().x * scaleDiff + screenw * screenmul;
		scrolly += cyf * board.getSize().y * scaleDiff + screenh * screenmul;

		this->scale = scale;
		if (scale)
		{
			fontw = font_w * scale;
			fonth = font_h * scale;
		}
		else
		{
			fontw = font_w / 2;
			fonth = font_h / 2;
		}
		LogicBlock::setFontSize(fontw, fonth, scale, (scale ? 2 * scale : 1));
		needsRecalc = true;
	}
}

void LogicSim::zoom(int scale, int screenw, int screenh)
{
	setZoom(this->scale + scale, screenw, screenh);
}

void LogicSim::setScroll(int x, int y)
{
	scrollx = x;
	scrolly = y;

	needsRecalc = true;
}

void LogicSim::scroll(int x, int y)
{
	if (!x && !y)
		return;

	if (scale > 0)
	{
		x = x / (scale + 1.f) * 3 / 2.f;
		y = y / (scale + 1.f) * 3 / 2.f;
	}
	if (held)
	{
		int dx = -x;
		int dy = -y;
		(*held).setPos((*held).getRelPos().x + dx, (*held).getRelPos().y + dy);
	}
	setScroll(scrollx + x * (scale ? scale * 2 : 1), scrolly + y * (scale ? scale * 2 : 1));
}

LogicBlock* LogicSim::getHeld()
{
	return held;
}

void LogicSim::reset()
{
	board.reset();
	board.tick();
}

void LogicSim::setWireVisability(bool state)
{
	visibleWires = state;
	needsRedraw = true;
}

size_t LogicSim::getWireCount()
{
	return wireCount;
}
