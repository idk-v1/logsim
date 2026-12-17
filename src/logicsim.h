#pragma once

#include "connector.h"
#include "logicblock.h"

#include <SDL3/SDL.h>

#include <vector>
#include <string>

struct LogicSim
{
	LogicSim();

	LogicBlock& getBoard();

	void recalc();

	void connect(LogicBlock& a, const std::string& aIndex, LogicBlock& b, 
		const std::string& bIndex, bool aIn = false, bool bIn = true);

	bool sortConnections();
	float getSortProg();
	void buildFastBasicTick();

	LogicBlock& add(const LogicBlock& block);

	void tick();
	void interact(int mousex, int mousey, int oldmousex, int oldmousey, bool click, bool oldclick);

	void draw(SDL_Surface* surface, bool paused);
	void setNeedsRedraw();

	void setZoom(int scale, int screenw, int screenh, int mousex, int mousey);
	void zoom(int scale, int screenw, int screenh, int mousex, int mousey);
	void setScroll(int x, int y);
	void scroll(int x, int y);

	LogicBlock* getHeld();

	void reset();
	void setWireVisability(bool state);

	size_t getWireCount();
	size_t getVisWireCount();


private:
	bool visibleWires = true;
	bool needsRecalc = true;
	bool needsRedraw = true;
	char sorting = 0;
	int scale = 0;
	int fontw = 0;
	int fonth = 0;
	int scrollx = 0;
	int scrolly = 0;
	size_t wireCount = 0;

	std::vector<Connector> tempSortVec;
	std::vector<Connector*> visWires;
	size_t sortProg = 0;

	LogicBlock* held = NULL;

	SDL_Surface* rendered = NULL;

	std::vector<LogicBlock*> fastBasicTick;
	size_t basicBlockCount = 0;

	LogicBlock board;
	std::vector<Connector> connections;
	std::vector<Connector> connectionsIn;
	std::vector<Connector> connectionsOut;
	std::vector<Connector> connectionsInOut;
};