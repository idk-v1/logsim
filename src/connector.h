#pragma once

#include "logicblock.h"

#include <SDL3/SDL.h>

#include <string>

struct Connector
{
	Connector(LogicBlock* a, const std::string& aIndex, LogicBlock* b, 
		const std::string& bIndex, bool aIn, bool bIn);

	WriteData* getPort(bool a);

	bool tick();

	// state:
	// -1: force off
	// -2: normal
	//  0: only off
	//  1: only on
	void draw(SDL_Surface* surface, int state);

	LogicBlock* a, * b;
	int aIndex = 0, bIndex = 0;
	bool aIn = false, bIn = false;
	bool hidden = false;

	static Uint32 wireOnColor;
	static Uint32 wireOffColor;
};

#define inout true, false
#define inin true, true
#define outout false, false
#define outin false, true