#include "connector.h"

#include "../graphics/graphics.h"
#include "../graphics/bulletinV1_font.h"
#include "logicsim.h"

Connector::Connector(LogicBlock* a, const std::string& aIndex, 
	LogicBlock* b, const std::string& bIndex, bool aIn, bool bIn) :
	a(a), b(b), aIn(aIn), bIn(bIn)
{
	this->aIndex = a->getConnectionIndex(aIndex, aIn);
	this->bIndex = b->getConnectionIndex(bIndex, bIn);

	if (this->aIndex == -1)
		printf("%s.%c[%s] doesn't exist\n", a->getLabel().data(), aIn ? 'i' : 'o', aIndex.data());
	if (this->bIndex == -1)
		printf("%s.%c[%s] doesn't exist\n", b->getLabel().data(), bIn ? 'i' : 'o', bIndex.data());
}

WriteData* Connector::getPort(bool a)
{
	if (a)
	{
		if (aIn)
			return &this->a->input[0];
		return &this->a->output[0];
	}
	if (bIn)
		return &this->b->input[0];
	return &this->b->output[0];
}

bool Connector::tick()
{
	WriteData* aport = getPort(true);
	WriteData* bport = getPort(false);

	if (aport[aIndex].data || !bport[bIndex].written)
		bport[bIndex].data = aport[aIndex].data;
	bport[bIndex].written = true;

	hidden = (a->isHidden() || b->isHidden());
	return !hidden;
}

void Connector::draw(SDL_Surface* surface, int state)
{
	if (hidden)
		return;

	Uint32 on = rgb(255, 255, 0);
	Uint32 off = rgb(63, 63, 0);

	WriteData* aport = getPort(true);
	WriteData* bport = getPort(false);

	Uint32 bgColorOn = rgb(63, 63, 63);
	Uint32 bgColorBright = rgb(127, 127, 127);
	Uint32 bgColorOff = rgb(31, 31, 31);

	if ((int)aport[aIndex].data == state || state == -1 || state == -2)
	{

		Uint32 color = (aport[aIndex].data ? on : off);
		Uint32 colorb = (bport[bIndex].data ? on : off);
		XYCoord p0 = a->getConnectionPos(aIndex, aIn);
		XYCoord p1 = b->getConnectionPos(bIndex, bIn);

		if (state == -1) // draw as off
		{
			color = off;
			colorb = off;
		}
			
		int offset = (p1.y - b->getPos().y) / 2;
		drawLineFromPoints(surface, p0.x, p0.y, p1.x - offset, p0.y, color);
		drawLineFromPoints(surface, p1.x - offset, p0.y, p1.x - offset, p1.y, color);
		drawLineFromPoints(surface, p1.x - offset, p1.y, p1.x, p1.y, color);

		if (aport[aIndex].data || state == -1)
			drawCircle(surface, p0.x, p0.y, LogicBlock::fontw / 2, color);
		if (bport[bIndex].data || state == -1)
			drawCircle(surface, p1.x, p1.y, LogicBlock::fontw / 2, colorb);
	}
}