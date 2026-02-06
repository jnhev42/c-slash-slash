#pragma once
class DrawingSurface; 
class FilterPoints
{
public:
	virtual bool filter(DrawingSurface* surface, int& x, int& y, unsigned int& uiColour, bool setting) = 0;
	virtual int filterConvertRealToVirtualXPosition(int x) { return x; }
	virtual int filterConvertRealToVirtualYPosition(int y) { return y; }
	virtual int filterConvertVirtualToRealXPosition(int x) { return x; }
	virtual int filterConvertVirtualToRealYPosition(int y) { return y; }
};
