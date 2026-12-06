#pragma once

#include "logicblock.h"

#include <SDL3/SDL.h>

#include <map>
#include <string>

struct Connector
{
	Connector(LogicBlock* a, const std::string& aIndex, LogicBlock* b, 
		const std::string& bIndex, bool aIn, bool bIn);

	void tick();

	// state:
	// -1: force off
	// -2: normal
	//  0: only off
	//  1: only on
	void draw(SDL_Surface* surface, int state, bool visible);

	// i hate references
	LogicBlock* a, * b;
	int aIndex, bIndex;
};

#define inout true, false
#define inin true, true
#define outout false, false
#define outin false, true