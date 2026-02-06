#pragma once
class BaseEngine;
class Font;
#include <assert.h>
#include "FilterPoints.h"
class DrawingSurface
{
public:
	DrawingSurface(BaseEngine* m_pCreatorEngine);
	~DrawingSurface() {
        if (m_pSDLSurface)
            SDL_FreeSurface(m_pSDLSurface);
    }
	void createSurface(int iWidth, int iHeight)
	{
		m_pSDLSurface = SDL_CreateRGBSurface(0, iWidth, iHeight, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
	}
	operator SDL_Surface*() { return m_pSDLSurface; }
	inline void rawSetPixel(int iX, int iY, unsigned int uiColour)
	{
		CHECK_WRITE_SURFACE(this);
		if (iX < 0 || iX >= getSurfaceWidth() || iY < 0 || iY >= getSurfaceHeight())
		{
			std::cout << "Error in setting pixel- should never happen!" << std::endl;
		}
		((unsigned int *)m_pSDLSurface->pixels)[iX + iY * getIntsPerWindowRow()] = 0xff000000 | uiColour;
	}
	inline void setPixel(int iX, int iY, unsigned int uiColour)
	{
		if (m_pFilter != nullptr)
			if (!m_pFilter->filter(this, iX, iY, uiColour, true))
				return; 
		rawSetPixel(iX, iY, 0xff000000 | uiColour); 
	}
	inline unsigned int getPixel(int iX, int iY)
	{
		unsigned int uiColour = 0; 
		if (m_pFilter != nullptr)
			if ( !m_pFilter->filter(this, iX, iY, uiColour, false) )
				return 0; 
		return rawGetPixel( iX, iY );
	}
	inline unsigned int rawGetPixel(int iX, int iY) const
	{
		if ((iX < 0) || (iX >= getSurfaceWidth()) || (iY < 0) || (iY >= getSurfaceHeight()))
			return 0;
		return ((unsigned int *)m_pSDLSurface->pixels)[iX + iY * getIntsPerWindowRow()];
	}
	void drawLine(double fX1, double fY1, double fX2, double fY2, unsigned int uiColour);
	void drawThickLine(double fX1, double fY1, double fX2, double fY2, unsigned int uiColour, int iThickness);
	void drawVerticalSidedRegion(
		double fX1, double fX2,
		double fY1a, double fY2a,
		double fY1b, double fY2b,
		unsigned int uiColour);
	void drawRectangle(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour);
	void drawOval(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour);
	void rawDrawOval(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour);
	void drawHollowOval(int iX1, int iY1, int iX2, int iY2,
		int iX3, int iY3, int iX4, int iY4,
		unsigned int uiColour);
	void drawPolygon(int iPoints, double* pXArray, double* pYArray, unsigned int uiColour);
	void drawFastString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont);
	void drawScalableString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont);
	void drawShortenedArrow(int iX1, int iY1, int iX2, int iY2, int iShortenedStart, int iShortenedEnd, unsigned int uiColour, int iThickness, int iHeadSize);
	void drawShortenedLine(int iX1, int iY1, int iX2, int iY2, int iShortenedStart, int iShortenedEnd, unsigned int uiColour, int iThickness);
	void drawTriangle(
		double fX1, double fY1,
		double fX2, double fY2,
		double fX3, double fY3,
		unsigned int uiColour);
	unsigned int getIntsPerWindowRow() const
	{
		return m_pSDLSurface->pitch / sizeof(unsigned int);
	}
	int getSurfaceWidth() const
	{
		return m_pSDLSurface->w;
	}
	int getSurfaceHeight() const
	{
		return m_pSDLSurface->h;
	}
	void copyEntireSurface(DrawingSurface* pFrom);
	void copyRectangleFrom(DrawingSurface* pFrom, int iX, int iY, int iWidth, int iHeight, int iSourceOffsetX=0, int iSourceOffsetY=0);
	static const double MY_PI;
	static double getAngle(double tX1, double tY1, double tX2, double tY2);
	void fillSurface(unsigned int uiPixelColour)
	{
		SDL_Rect rect; rect.x = 0; rect.y = 0; rect.w = getSurfaceWidth(); rect.h = getSurfaceHeight();
		mySDLTempUnlockSurface();
		::SDL_FillRect(m_pSDLSurface, &rect, 0xff000000 | uiPixelColour); 
		mySDLTempRelockSurface();
	}
	void setDrawPointsFilter(FilterPoints* pFilter) { m_pFilter = pFilter; }
	FilterPoints* getDrawPointsFilter() const { return m_pFilter; }
	int getVirtualMinX() { return convertRealToVirtualXPosition(0); }
	int getVirtualMinY() { return convertRealToVirtualYPosition(0); }
	int getVirtualMaxX() { return convertRealToVirtualXPosition( this->getSurfaceWidth() ); }
	int getVirtualMaxY() { return convertRealToVirtualYPosition(this->getSurfaceHeight()); }
	int getVirtualRedrawMinX();
	int getVirtualRedrawMinY();
	int getVirtualRedrawMaxX();
	int getVirtualRedrawMaxY();
	int getRealRedrawMinX();
	int getRealRedrawMinY();
	int getRealRedrawMaxX();
	int getRealRedrawMaxY();
	int convertRealToVirtualXPosition(int x)
	{
		if (m_pFilter)
			return m_pFilter->filterConvertRealToVirtualXPosition(x);
		else
			return x;
	}
	int convertRealToVirtualYPosition(int y)
	{
		if (m_pFilter)
			return m_pFilter->filterConvertRealToVirtualYPosition(y);
		else
			return y;
	}
	int convertVirtualToRealXPosition(int x)
	{
		if (m_pFilter)
			return m_pFilter->filterConvertVirtualToRealXPosition(x);
		else
			return x;
	}
	int convertVirtualToRealYPosition(int y)
	{
		if (m_pFilter)
			return m_pFilter->filterConvertVirtualToRealYPosition(y);
		else
			return y;
	}
private:
	FilterPoints * m_pFilter;
public:
	void mySDLLockSurface()
	{
		mySDLSurfaceLockedCount++;
		if (SDL_MUSTLOCK(m_pSDLSurface))
		{
			if (mySDLSurfaceLockedCount == 1)
				SDL_LockSurface(m_pSDLSurface);
		}
	}
	void mySDLUnlockSurface()
	{
		mySDLSurfaceLockedCount--;
		if (SDL_MUSTLOCK(m_pSDLSurface))
		{
			if (mySDLSurfaceLockedCount == 0)
				SDL_UnlockSurface(m_pSDLSurface);
		}
	}
	void checkBlitable()
	{ 
		if (mySDLSurfaceLockedCount > 0 && !m_bTempUnlocked)
			std::cout << "WARNING: Attempted blit to locked surface. Please use mySDLTempUnlockSurface() on the surface before the blit, then mySDLTempRelockSurface() afterwards. (SDL limitation on some platforms.)" << std::endl;
	}
	void checkWritable()
	{ 
		if (mySDLSurfaceLockedCount <= 0 || m_bTempUnlocked )
			std::cout << "WARNING: Attempted write to surface without locking it. Please use mySDLLockSurface() before writing to the raw bytes, and mySDLUnlockSurface() afterwards." << std::endl;
	}
	void mySDLTempUnlockSurface()
	{
		m_bTempUnlocked = true;
		if (SDL_MUSTLOCK(m_pSDLSurface))
		{
			if (mySDLSurfaceLockedCount > 0) 
			{
				SDL_UnlockSurface(m_pSDLSurface);
			}
		}
	}
	void mySDLTempRelockSurface()
	{
		m_bTempUnlocked = false;
		if (SDL_MUSTLOCK(m_pSDLSurface))
		{
			if (mySDLSurfaceLockedCount > 0) 
			{
				SDL_LockSurface(m_pSDLSurface);
			}
		}
	}
	void mySDLUpdateTexture(SDL_Texture* pSDL2Texture)
	{
		SDL_UpdateTexture(pSDL2Texture, NULL, m_pSDLSurface->pixels, m_pSDLSurface->pitch);
	}
	void removeBoundsCheck()
	{
		checkBoundsForDrawings = false;
	}
	void addBoundsCheck(int top, int bottom, int left, int right)
	{
		checkBoundsForDrawings = true;
		m_iBoundsTop = top;
		m_iBoundsBottom = bottom;
		m_iBoundsLeft = left;
		m_iBoundsRight = right;
	}
	void setTransparentColour(unsigned int colour)
	{
		unsigned int * puiDest = ((unsigned int *)m_pSDLSurface->pixels);
		for (int i = 0; i < getSurfaceHeight(); i++)
			for (int j = 0; j < getSurfaceWidth(); j++)
			{
				if (*puiDest == colour) 
					*puiDest = *puiDest & 0x00ffffff;
				else 
					*puiDest = *puiDest | 0xff000000;
				puiDest++;
			}
	}
	void setOpaque()
	{
		unsigned int * puiDest = ((unsigned int *)m_pSDLSurface->pixels);
		for (int i = 0; i < getSurfaceHeight(); i++)
			for (int j = 0; j < getSurfaceWidth(); j++)
			{
				*puiDest = *puiDest | 0xff000000;
				puiDest++;
			}
	}
	void setAlpha(unsigned int alpha)
	{
		alpha = alpha << 24;
		unsigned int * puiDest = ((unsigned int *)m_pSDLSurface->pixels);
		for (int i = 0; i < getSurfaceHeight(); i++)
			for (int j = 0; j < getSurfaceWidth(); j++)
			{
				*puiDest = (*puiDest & 0x00ffffff) | alpha;
				puiDest++;
			}
	}
private:
	int mySDLSurfaceLockedCount;
	SDL_Surface *m_pSDLSurface;
	BaseEngine* m_pCreatorEngine;
private:
	bool checkBoundsForDrawings;
	int m_iBoundsTop;
	int m_iBoundsBottom;
	int m_iBoundsLeft;
	int m_iBoundsRight;
	bool m_bTempUnlocked;
};
