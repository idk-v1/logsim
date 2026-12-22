#include "connector.h"

#include "../graphics/graphics.h"
#include "../graphics/bulletinV1_font.h"
#include "logicsim.h"

Uint32 Connector::wireOnColor = 0;
Uint32 Connector::wireOffColor = 0;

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
	hidden = (a->isHidden() || b->isHidden());
	if (hidden)
		return;

	WriteData* aport = getPort(true);
	WriteData* bport = getPort(false);

	if ((int)aport[aIndex].data == state || state == -1 || state == -2)
	{

		Uint32 color = (aport[aIndex].data ? wireOnColor : wireOffColor);
		Uint32 colorb = (bport[bIndex].data ? wireOnColor : wireOffColor);
		XYCoord p0 = a->getConnectionPos(aIndex, aIn);
		XYCoord p1 = b->getConnectionPos(bIndex, bIn);

		if (state == -1) // draw as off
		{
			color = wireOffColor;
			colorb = wireOffColor;
		}
			
		int offset = (p1.y - b->getPos().y) / 2;
		int offseta = (p0.y - a->getPos().y) / 2;
		int w0x, w0y, w1x, w1y;
		int wrapx = p0.x + (p0.x > p1.x && !aIn) * offseta;
		int wrapy = (p0.x > p1.x && !aIn) ?
			(a->getPos().y + (p0.y < p1.y ? 
				a->getSize().y + offseta : -offseta)) : p0.y;
		int points[] = 
		{
			p0.x,          p0.y,

			wrapx,         p0.y,

			wrapx,         wrapy,

			p1.x - offset, wrapy,
			p1.x - offset, p1.y,
			p1.x,          p1.y
		};
		w1x = points[0];
		w1y = points[1];
		int start = 2;
		for (int i = start; i + 1 < sizeof(points) / sizeof(int); i += 2)
		{
			w0x = w1x;
			w0y = w1y;
			w1x = points[i + 0];
			w1y = points[i + 1];
			drawLineFromPoints(surface, w0x, w0y, w1x, w1y, color);
		}

		if (b->getLabelIndex() != BuiltInBlocks::LED)
		{
			if (aport[aIndex].data || state == -1)
				drawCircle(surface, p0.x, p0.y, LogicBlock::fontw / 2, color);
			if (bport[bIndex].data || state == -1)
				drawCircle(surface, p1.x, p1.y, LogicBlock::fontw / 2, colorb);
		}
	}
}