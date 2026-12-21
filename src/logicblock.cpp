#include "logicblock.h"

#include "../graphics/graphics.h"
#include "../graphics/bulletinV1_font.h"

int LogicBlock::fontw = 0;
int LogicBlock::fonth = 0;
int LogicBlock::fontsize = 0;
int LogicBlock::posMul = 1;

size_t LogicBlock::blockCount = 0;

std::vector<LogicTemplate> LogicBlock::templs;

LogicBlock::LogicBlock(const std::string& in, const std::string& out, const std::string& label, bool exclReset)
{
	this->label = findTempl(label);
	if (this->label == -1)
	{
		this->label = templs.size();
		LogicTemplate temp(in, out, label);
		input.resize(temp.input.size(), {0});
		output.resize(temp.output.size(), {0});
		templs.push_back(temp);
	}
	else
	{
		input.resize(templs[this->label].input.size(), {0});
		output.resize(templs[this->label].output.size(), {0});
		++templs[this->label].count;
	}

	input.shrink_to_fit();
	output.shrink_to_fit();

	if (label == "on")
		output[0].data = 1;

	excludeReset = exclReset;

	++blockCount; 
}

void LogicBlock::tickRec()
{
	switch (label)
	{
	case BuiltInBlocks::And: // and
		output[0].data = input[0].data & input[1].data; break;
	case BuiltInBlocks::Or: // or
		output[0].data = input[0].data | input[1].data; break;
	case BuiltInBlocks::Nor: // nor
		output[0].data = ~(input[0].data | input[1].data) & 1; break;
	case BuiltInBlocks::Nand: // nand
		output[0].data = ~(input[0].data & input[1].data) & 1; break;
	case BuiltInBlocks::Xnor: // xnor
		output[0].data = ~(input[0].data != input[1].data) & 1; break;
	case BuiltInBlocks::Xor: // xor
		output[0].data = input[0].data != input[1].data; break;
	case BuiltInBlocks::Not: // not
		output[0].data = ~input[0].data & 1; break;
	case BuiltInBlocks::Delay: // delay
		output[0].data = input[0].data; break;
	case BuiltInBlocks::LED: // led
		changed = (input[0].lastdata != input[0].data);
		input[0].lastdata = input[0].data;
		output[0].data = input[0].data; break;
	case BuiltInBlocks::On: // on
	case BuiltInBlocks::Off: // off
		break;
	case BuiltInBlocks::Toggle: // toggle
		changed = (output[0].lastdata != output[0].data);
		output[0].lastdata = output[0].data;
		break;
	case BuiltInBlocks::Button: // button
		changed = (output[0].lastdata != output[0].data);
		output[0].lastdata = output[0].data;
		output[0].data = 0; break;

	default:
		for (auto& b : blocks)
			b.tick();
	}
}

void LogicBlock::tick()
{
	switch (label)
	{
	case BuiltInBlocks::And: // and
		output[0].data = input[0].data & input[1].data; break;
	case BuiltInBlocks::Or: // or
		output[0].data = input[0].data | input[1].data; break;
	case BuiltInBlocks::Nor: // nor
		output[0].data = ~(input[0].data | input[1].data) & 1; break;
	case BuiltInBlocks::Nand: // nand
		output[0].data = ~(input[0].data & input[1].data) & 1; break;
	case BuiltInBlocks::Xnor: // xnor
		output[0].data = ~(input[0].data != input[1].data) & 1; break;
	case BuiltInBlocks::Xor: // xor
		output[0].data = input[0].data != input[1].data; break;
	case BuiltInBlocks::Not: // not
		output[0].data = ~input[0].data & 1; break;
	case BuiltInBlocks::Delay: // delay
		output[0].data = input[0].data; break;
	case BuiltInBlocks::LED: // led
		changed = (input[0].lastdata != input[0].data);
		input[0].lastdata = input[0].data;
		output[0].data = input[0].data; break;
	case BuiltInBlocks::On: // on
	case BuiltInBlocks::Off: // off
		break;
	case BuiltInBlocks::Toggle: // toggle
		changed = (output[0].lastdata != output[0].data);
		output[0].lastdata = output[0].data;
		break;
	case BuiltInBlocks::Button: // button
		changed = (output[0].lastdata != output[0].data);
		output[0].lastdata = output[0].data;
		output[0].data = 0; break;
	}
}

void LogicBlock::interact(int mousex, int mousey, int oldmousex, int oldmousey, bool click, bool oldclick, 
	bool& found, LogicBlock** held, bool& expanded)
{
	for (auto& b : blocks)
		b.interact(mousex, mousey, oldmousex, oldmousey, click, oldclick, found, held, expanded);

	bool mouseOverWhole = (!hidden && mousex >= bx && mousex <= bx + w && 
		mousey >= by &&	mousey <= by + h);
	bool mouseOverBody = mouseOverWhole && (mousey >= by + fonth);
	bool mouseOverTitle = mouseOverWhole && (mousey <= by + fonth);
	bool mouseOverExpand = mouseOverTitle && (mousex >= bx + w - fontw);
	bool mouseOverMove = (mouseOverTitle && ((mousex <= bx + w - fontw) || !blocks.size())) 
		|| (mouseOverWhole && label == BuiltInBlocks::LED );

	bool clickOnce = click && !oldclick;
	bool clickHold = click;

	if (clickOnce)
	{
		if (mouseOverMove)
		{
			found = true;
			*held = this;
		}
	}
	else if (clickHold)
	{
		if (held && *held == this)
		{
			x += (float)(mousex - oldmousex) / (float)posMul;
			y += (float)(mousey - oldmousey) / (float)posMul;
			x = std::max(5.f, x);
			y = std::max(5.f, y);
			found = true;
		}
	}

	if (mouseOverExpand && clickOnce && blocks.size())
	{
		setExpand(!expand);
		expanded = true;
	}

	if (label == BuiltInBlocks::Toggle) // toggle
	{
		if (mouseOverBody && clickOnce)
			output[0].data ^= 1;
	}
	else if (label == BuiltInBlocks::Button) // button
		output[0].data |= (mouseOverBody && clickOnce);
}

LogicBlock& LogicBlock::add(const LogicBlock& block)
{
	blocks.push_back(block);
	return blocks.back();
}

void LogicBlock::setPos(float x, float y)
{
	this->x = std::max(x, 5.f);
	this->y = std::max(y, 5.f);
}

void LogicBlock::setExpand(bool expand)
{
	this->expand = expand;
}

void LogicBlock::recalc(int px, int py, bool expanded)
{
	if (!expanded)
	{
		w = 0;
		h = 0;
		bx = 0;
		by = 0;
		this->hidden = true;
		for (auto& b : blocks)
			b.recalc(bx, by, false);
		return;
	}

	this->hidden = false;

	bx = px + x * posMul + fonth;
	by = py + y * posMul + fontw;
	for (auto& b : blocks)
		b.recalc(bx, by, expand);

	uint32_t maxLabel = 1;
	for (int i = 0; i < input.size() || i < output.size(); ++i)
	{
		uint32_t inLen = 0;
		uint32_t outLen = 0;

		if (i < input.size())
		{
			getTextSize(templs[label].input[i].data(), fontsize, &inLen, NULL);
		}
		if (i < output.size())
		{
			getTextSize(templs[label].output[i].data(), fontsize, &outLen, NULL);
		}
		maxLabel = std::max(maxLabel, 2 * fontw + inLen + outLen);
	}
	// fit name or at least 1 if blank
	uint32_t labelw = 0;
	getTextSize(templs[label].name.data(), fontsize, &labelw, NULL);
	w = (int)std::max(maxLabel, labelw);
	if (expand)
		for (auto& b : blocks)
			if (b.w)
				w = std::max(w, (int)(b.x * posMul + b.w));

	// 2*font_h for input/output on sides
	w += 4 * fontw;

	// fit max of input or output length or at least 1
	h = (fonth - fontw) + fonth * std::max(1ull, std::max(input.size(), output.size()));
	if (expand)
		for (auto& b : blocks)
			if (b.h)
				h = std::max(h, (int)(b.y * posMul + b.h));

	// hfont_h for title
	h += fonth;

	if (label == BuiltInBlocks::LED)
	{
		w = h = posMul * 19;
	}
}

void LogicBlock::draw(SDL_Surface* surface, LogicBlock* held)
{
	if (bx >= surface->w || by >= surface->h || bx + w < 0 || by + h < 0)
		return;

	Uint32 on = rgb(255, 255, 0);
	Uint32 off = rgb(63, 63, 0);
	Uint32 bgColorOn = rgb(63, 63, 63);
	Uint32 bgColorBright = rgb(127, 127, 127);
	Uint32 bgColorOff = rgb(31, 31, 31);
	Uint32 titlebarColor = rgb(15, 15, 15);
	Uint32 inputsColor = rgb(63, 15, 15);
	Uint32 outputsColor = rgb(63, 15, 15);
	Uint32 expandButtonColor = rgb(95, 95, 95);
	Uint32 textColor = rgb(255, 255, 255);
	Uint32 outlineColor = rgb(127, 127, 127);
	Uint32 outlineHeldColor = rgb(127, 255, 31);

	if (label != BuiltInBlocks::LED && label != BuiltInBlocks::Toggle && label != BuiltInBlocks::Button)
	{
		drawRect(surface, bx, by, w, h, 
			label == BuiltInBlocks::On ? bgColorBright : bgColorOff); // bg
		drawRect(surface, bx, by, w, fonth, titlebarColor); // titlebar
		drawRect(surface, bx, by + fonth, fontw, h - fonth, inputsColor); // inputs
		drawRect(surface, bx + w - fontw, by + fonth, fontw, h - fonth, outputsColor); // outputs
		if (blocks.size())
		{
			// expand button
			drawRect(surface, bx + w - fontw, by, fontw, fonth, expandButtonColor);
			drawRect(surface, bx + w - fontw,
				by + fonth / 2 - ceilf(fontw / 6.f), fontw, fontw / 3, textColor);
			if (!expand)
				drawRect(surface, bx + w - fontw + fontw / 2 - floor(fontw / 6.f),
					by + fonth / 2 - ceil(fontw / 2.f), fontw / 3, fontw, textColor);
		}
		drawText(surface, bx + fontw, by, fontsize, textColor, templs[label].name.data()); // title

		for (int i = 0; i < input.size(); ++i)
		{
			XYCoord xy = getConnectionPos(i, true);
			drawTextA(surface, xy.x + fontw, xy.y, -1, 0, fontsize,
				textColor, templs[label].input[i].data());
		}
		for (int i = 0; i < output.size(); ++i)
		{
			XYCoord xy = getConnectionPos(i, false);
			drawTextA(surface, xy.x - fontw, xy.y, 1, 0, fontsize,
				textColor, templs[label].output[i].data());
		}

		drawRectOut(surface, bx - 1, by - 1, w + 2, h + 2, 1,
			held == this ? outlineHeldColor : outlineColor);
	}

	if (expand)
		for (auto& b : blocks)
			b.draw(surface, held);
}

void LogicBlock::drawSpecial(SDL_Surface* surface, LogicBlock* held, bool redraw)
{
	if (bx >= surface->w || by >= surface->h || bx + w < 0 || by + h < 0)
		return;

	Uint32 on = rgb(255, 255, 0);
	Uint32 off = rgb(63, 63, 0);
	Uint32 bgColorOn = rgb(63, 63, 63);
	Uint32 bgColorBright = rgb(127, 127, 127);
	Uint32 bgColorDark = rgb(23, 23, 23);
	Uint32 bgColorOff = rgb(31, 31, 31);
	Uint32 titlebarColor = rgb(15, 15, 15);
	Uint32 inputsColor = rgb(63, 15, 15);
	Uint32 outputsColor = rgb(63, 15, 15);
	Uint32 expandButtonColor = rgb(95, 95, 95);
	Uint32 textColor = rgb(255, 255, 255);
	Uint32 outlineColor = rgb(127, 127, 127);
	Uint32 outlineHeldColor = rgb(127, 255, 31);

	if (label == BuiltInBlocks::LED)
	{
		if (redraw || changed)
		{
			drawRect(surface, bx, by, w, h, input[0].data ? bgColorBright : bgColorDark);
			if (held == this)
				drawRectOut(surface, bx, by, w, h, 1, outlineHeldColor);
		}
	}
	else if (label == BuiltInBlocks::Button || label == BuiltInBlocks::Toggle)
	{
		drawRect(surface, bx, by, w, h, output[0].data ? bgColorBright : bgColorDark);
		drawRect(surface, bx, by, w, fonth, titlebarColor); // titlebar
		drawRect(surface, bx, by + fonth, fontw, h - fonth, inputsColor); // inputs
		drawRect(surface, bx + w - fontw, by + fonth, fontw, h - fonth, outputsColor); // outputs
		drawText(surface, bx + fontw, by, fontsize, textColor, templs[label].name.data()); // title

		for (int i = 0; i < input.size(); ++i)
		{
			XYCoord xy = getConnectionPos(i, true);
			drawTextA(surface, xy.x + fontw, xy.y, -1, 0, fontsize,
				textColor, templs[label].input[i].data());
		}
		for (int i = 0; i < output.size(); ++i)
		{
			XYCoord xy = getConnectionPos(i, false);
			drawTextA(surface, xy.x - fontw, xy.y, 1, 0, fontsize,
				textColor, templs[label].output[i].data());
		}

		drawRectOut(surface, bx - 1, by - 1, w + 2, h + 2, 1,
			held == this ? outlineHeldColor : outlineColor);
	}
	else
		if (expand)
			for (auto& b : blocks)
				b.drawSpecial(surface, held, redraw);
}

XYCoord LogicBlock::getConnectionPos(int index, bool isInput)
{
	if (index == -1)
		return XYCoord();

	int y = by + (fonth - fontw) + (index + 1) * fonth;
	int x = bx;
	if (!isInput)
		x += w - fontw;

	return XYCoord(x + fontw / 2, y + fontw / 2);
}

int LogicBlock::getConnectionIndex(const std::string& name, bool isInput)
{
	int index = 0;
	if (isInput)
	{
		for (int i = 0; i < input.size(); ++i)
		{
			if (templs[label].input[i] == name)
				return index;
			++index;
		}
	}
	else
	{
		for (int i = 0; i < output.size(); ++i)
		{
			if (templs[label].output[i] == name)
				return index;
			++index;
		}
	}
	return -1;
}

void LogicBlock::resetWrittenTo()
{
	uint64_t mask8 = 0x0505050505050505;
	uint32_t mask4 = 0x05050505;
	uint16_t mask2 = 0x0505;
	if (input.size() == 1)
	{
		input[0].written = 0;
	}
	else if (input.size() == 2)
	{
		input[0].written = 0;
		input[1].written = 0;
	}
	else
	{
		int i = 0;
		for (; i + 7 < input.size(); i += 8)
			*((uint64_t*)&input[i]) &= mask8;
		if (i + 3 < input.size())
		{
			*((uint32_t*)&input[i]) &= mask4;
			i += 4;
		}
		if (i + 1 < input.size())
		{
			*((uint16_t*)&input[i]) &= mask2;
			i += 2;
		}
		if (i < input.size())
			input[i].written = 0;
	}

	if (output.size() == 1)
	{
		output[0].written = 0;
	}
	else if (output.size() == 2)
	{
		output[0].written = 0;
		output[1].written = 0;
	}
	else
	{
		int i = 0;
		for (; i + 7 < output.size(); i += 8)
			*((uint64_t*)&output[i]) &= mask8;
		if (i + 3 < output.size())
		{
			*((uint32_t*)&output[i]) &= mask4;
			i += 4;
		}
		if (i + 1 < output.size())
		{
			*((uint16_t*)&output[i]) &= mask2;
			i += 2;
		}
		if (i < output.size())
			output[i].written = 0;
	}
}

void LogicBlock::resetWrittenToRec()
{
	uint64_t mask8 = 0x0505050505050505;
	uint32_t mask4 = 0x05050505;
	uint16_t mask2 = 0x0505;
	int i = 0;
	for (; i + 7 < input.size(); i += 8)
		*((uint64_t*)&input[i]) &= mask8;
	if (i + 3 < input.size())
	{
		*((uint32_t*)&input[i]) &= mask4;
		i += 4;
	}
	if (i + 1 < input.size())
	{
		*((uint16_t*)&input[i]) &= mask2;
		i += 2;
	}
	if (i < input.size())
		input[i].written = 0;

	i = 0;
	for (; i + 7 < output.size(); i += 8)
		*((uint64_t*)&output[i]) &= mask8;
	if (i + 3 < output.size())
	{
		*((uint32_t*)&output[i]) &= mask4;
		i += 4;
	}
	if (i + 1 < output.size())
	{
		*((uint16_t*)&output[i]) &= mask2;
		i += 2;
	}
	if (i < output.size())
		output[i].written = 0;

	for (auto& b : blocks)
		b.resetWrittenToRec();
}

bool LogicBlock::isHidden() const
{
	return hidden;
}

bool LogicBlock::isExpanded() const
{
	return expand;
}

XYCoord LogicBlock::getPos() const
{
	return XYCoord(bx, by);
}

XYCoord LogicBlock::getRelPos() const
{
	return XYCoord(x, y);
}

XYCoord LogicBlock::getSize() const
{
	return XYCoord(w, h);
}

void LogicBlock::setFontSize(int w, int h, int fontsize, int posMul)
{
	fontw = w;
	fonth = h;
	LogicBlock::fontsize = fontsize;
	LogicBlock::posMul = posMul;
}

std::string LogicBlock::getLabel()
{
	return templs[label].name;
}

int LogicBlock::getLabelIndex()
{
	return label;
}

std::list<LogicBlock>& LogicBlock::getBlocks()
{
	return blocks;
}

int LogicBlock::findTempl(const std::string& name)
{
	for (size_t i = 0; i < templs.size(); ++i)
		if (name == templs[i].name)
			return i;
	return -1;
}

void LogicBlock::reset()
{
	if (excludeReset)
		return;
	for (size_t i = 0; i < input.size(); ++i)
		input[i] = { 0 };
	for (size_t i = 0; i < output.size(); ++i)
		output[i] = { 0 };
	for (auto& b : blocks)
		b.reset();
}

void LogicBlock::buildFastBasicTick(std::vector<LogicBlock*>& vec, bool basic)
{
	if (basic)
	{
		if (label < BuiltInBlocks::Max)
			vec.push_back(this);
	}
	else
	{
		if (label >= BuiltInBlocks::Max)
			vec.push_back(this);
	}

	for (auto& b : blocks)
		b.buildFastBasicTick(vec, basic);
}

LogicTemplate::LogicTemplate(const std::string& in, const std::string& out, const std::string& label)
{
	const char* start = in.data();
	for (const char* c = start;; ++c)
	{
		if (*c == '|' || *c == 0)
		{
			if (c - start > 0)
			{
				bool inArray = false;
				int arraySize = 0;
				const char* nameEnd = c;
				for (const char* ch = start; ch != c; ++ch)
				{
					if (*ch == '[')
					{
						inArray = true;
						nameEnd = ch;
					}
					else if (*ch == ']')
						inArray = false;
					else if (inArray)
						arraySize = arraySize * 10 + (*ch - '0');
				}
				if (arraySize)
				{
					for (int i = 0; i < arraySize; ++i)
					{
						input.push_back(arrayToStr(std::string(start, nameEnd - start), i));
					}
				}
				else
				{
					input.push_back(std::string(start, nameEnd - start));
				}
			}
			start = c + 1;

			if (*c == 0)
				break;
		}
	}

	start = out.data();
	for (const char* c = start;; ++c)
	{
		if (*c == '|' || *c == 0)
		{
			if (c - start > 0)
			{
				bool inArray = false;
				int arraySize = 0;
				const char* nameEnd = c;
				for (const char* ch = start; ch != c; ++ch)
				{
					if (*ch == '[')
					{
						inArray = true;
						nameEnd = ch;
					}
					else if (*ch == ']')
						inArray = false;
					else if (inArray)
						arraySize = arraySize * 10 + (*ch - '0');
				}
				if (arraySize)
				{
					for (int i = 0; i < arraySize; ++i)
					{
						output.push_back(arrayToStr(std::string(start, nameEnd - start), i));
					}
				}
				else
				{
					output.push_back(std::string(start, nameEnd - start));
				}
			}
			start = c + 1;

			if (*c == 0)
				break;
		}
	}

	name = label;

	if (name == "and" || name == "or" || name == "nor" || name == "nand" ||
		name == "xnor" || name == "xor" || name == "not" || name == "delay" ||
		name == "on" || name == "off" || name == "toggle" || name == "button")
		count = 0; // logicsim defines these first so tick can work correctly with indexes
	else
		count = 1;
}
