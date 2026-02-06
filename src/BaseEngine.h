#ifndef BASEGAMEENGINE_H
#define BASEGAMEENGINE_H
#include "DisplayableObject.h"
#include "DrawingSurface.h"
#include "FontManager.h"
#include "DisplayableObjectContainer.h"
#include "SimpleImage.h"
#include "ImageManager.h"
class BaseEngine :
	public DisplayableObjectContainer, 
	public FilterPoints 
{
public:
	BaseEngine();
	virtual ~BaseEngine();
	int initialise(const char* szCaption, int iWindowWidth, int iWindowHeight, const char* szFontName, int iFontSize);
	void deinitialise(void);
	int mainLoop(void);
	bool handleEvent(SDL_Event* pEvent);
public:
	bool isKeyPressed(int iKeyCode) const;
	int getMouseXClickedDown() const { return m_iMouseXClickedDown; }
	int getMouseYClickedDown() const { return m_iMouseYClickedDown; }
	int getMouseXClickedUp() const { return m_iMouseXClickedUp; }
	int getMouseYClickedUp() const { return m_iMouseYClickedUp; }
	int getCurrentMouseX() const { return m_iCurrentMouseX; }
	int getCurrentMouseY() const { return m_iCurrentMouseY; }
	int getCurrentButtonStates() const { return m_iCurrentButtonStates; }
	void updateMouseInfo() 
	{
		m_iCurrentButtonStates = SDL_GetMouseState(&m_iCurrentMouseX, &m_iCurrentMouseY); 
	}
	void setExitWithCode(int iCode)
	{
		m_iExitWithCode = iCode;
	}
public:
	virtual void virtKeyUp(int iKeyCode);
	virtual void virtKeyDown(int iKeyCode);
	virtual void virtMouseMoved(int iX, int iY);
	virtual void virtMouseDown(int iButton, int iX, int iY);
	virtual void virtMouseUp(int iButton, int iX, int iY);
	virtual void virtRealMouseDown(int iButton, int iX, int iY) {}
	virtual void virtRealMouseUp(int iButton, int iX, int iY) {}
	virtual void virtMouseWheel(int x, int y, int which, int timestamp) {}
	virtual void virtTouchEvent(int type, int timestamp, SDL_TouchID touchID, SDL_FingerID fingerID, float x, float y, float dx, float dy, float pressure)
	{}
	virtual int virtInitialise();
	virtual void virtCreateWindows(const char* szCaption);
	virtual void virtCreateSurfaces();
	virtual void virtCleanUp(void);
	virtual void virtBackgroundMouseDown(int iButton, int iRealX, int iRealY, int iVirtualX, int iVirtualY) {}
public:
	void notifyObjectsAboutKeys(bool bNotifyObjectsYesNo) { m_bNotifyObjectsAboutKeys = bNotifyObjectsYesNo; }
	void notifyObjectsAboutMouse(bool bNotifyObjectsYesNo) { m_bNotifyObjectsAboutMouse = bNotifyObjectsYesNo; }
	void notifyTopObjectAboutMouseClick(bool bNotifyObjectsYesNo) { m_bNotifyTopObjectAboutMouse = bNotifyObjectsYesNo; }
	void notifyBottomObjectAboutMouseClick(bool bNotifyObjectsYesNo) { m_bNotifyBottomObjectAboutMouse = bNotifyObjectsYesNo; }
private:
	bool m_bNotifyObjectsAboutKeys;
	bool m_bNotifyObjectsAboutMouse;
	bool m_bNotifyTopObjectAboutMouse;
	bool m_bNotifyBottomObjectAboutMouse;
public:
	virtual void virtSetupBackgroundBuffer();
	void lockAndSetupBackground()
	{
		lockBackgroundForDrawing();
		virtSetupBackgroundBuffer();
		unlockBackgroundForDrawing();
		redrawDisplay();
	}
	virtual void virtDrawStringsUnderneath();
	virtual void virtDrawStringsOnTop();
	virtual void virtMainLoopStartIteration() {}
	virtual void virtMainLoopPreUpdate() {} 
	virtual void virtMainLoopDoBeforeUpdate() {} 
	virtual void virtMainLoopDoAfterUpdate() {} 
	virtual void virtMainLoopPostUpdate() {} 
	virtual bool virtCheckForUpdateTime(void);
	virtual void virtRenderScreen();
	virtual void virtPreDraw()
	{
	}
	virtual void virtPostDraw()
	{
	}
public:
	int getWindowWidth() const { return m_iWindowWidth; }
	int getWindowHeight() const { return m_iWindowHeight; }
	DrawingSurface* getForegroundSurface() { return m_pForegroundSurface; }
	DrawingSurface* getBackgroundSurface() { return m_pBackgroundSurface; }
	void lockForegroundForDrawing() { m_pForegroundSurface->mySDLLockSurface(); }
	void unlockForegroundForDrawing() { m_pForegroundSurface->mySDLUnlockSurface(); }
	void lockBackgroundForDrawing() { m_pBackgroundSurface->mySDLLockSurface(); }
	void unlockBackgroundForDrawing() { m_pBackgroundSurface->mySDLUnlockSurface(); }
	virtual void fillBackground(unsigned int uiPixelColour) 
	{ m_pBackgroundSurface->fillSurface(uiPixelColour); }
	virtual void copyAllBackgroundBuffer() { m_pForegroundSurface->copyEntireSurface(m_pBackgroundSurface);  }
	virtual void copyBackgroundPixels( int iRealPixelX, int iRealPixelY, int iWidth, int iHeight )
	{
		m_pForegroundSurface->copyRectangleFrom(m_pBackgroundSurface, iRealPixelX, iRealPixelY, iWidth, iHeight );
	}
	static void copySurface( DrawingSurface* from, DrawingSurface* to )
	{ 
		to->copyEntireSurface(from);
	}
	static void copyRectangleBetweenSurfaces(DrawingSurface* from, DrawingSurface* to, int iRealPixelX, int iRealPixelY, int iWidth, int iHeight)
	{
		to->copyRectangleFrom(from, iRealPixelX, iRealPixelY, iWidth, iHeight);
	}
	unsigned int getColour(int iColourIndex) const;
	inline void setForegroundPixel( int iVirtualX, int iVirtualY, unsigned int uiColour )
	{
		m_pForegroundSurface->setPixel( iVirtualX, iVirtualY, uiColour );
	}
	inline void setBackgroundPixel( int iVirtualX, int iVirtualY, unsigned int uiColour )
	{
		m_pBackgroundSurface->setPixel( iVirtualX, iVirtualY, uiColour );
	}
	void drawForegroundLine(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pForegroundSurface->drawLine( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawBackgroundLine(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pBackgroundSurface->drawLine( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawForegroundThickLine(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour, int iThickness)
	{
		m_pForegroundSurface->drawThickLine( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour, iThickness );
	}
	void drawBackgroundThickLine(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour, int iThickness)
	{
		m_pBackgroundSurface->drawThickLine( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour, iThickness );
	}
	void drawForegroundVerticalSidedRegion(
		double fVirtualX1, double fVirtualX2,
		double fVirtualY1a, double fVirtualY2a,
		double fVirtualY1b, double fVirtualY2b,
		unsigned int uiColour )
	{
		m_pForegroundSurface->drawVerticalSidedRegion( fVirtualX1, fVirtualX2, fVirtualY1a, fVirtualY2a, fVirtualY1b, fVirtualY2b, uiColour );
	}
	void drawBackgroundVerticalSidedRegion(
		double fVirtualX1, double fVirtualX2,
		double fVirtualY1a, double fVirtualY2a,
		double fVirtualY1b, double fVirtualY2b,
		unsigned int uiColour )
	{
		m_pBackgroundSurface->drawVerticalSidedRegion( fVirtualX1, fVirtualX2, fVirtualY1a, fVirtualY2a, fVirtualY1b, fVirtualY2b, uiColour );
	}
	void drawForegroundTriangle(
		int iVirtualX1, int iVirtualY1,
		int iVirtualX2, int iVirtualY2,
		int iVirtualX3, int iVirtualY3,
		unsigned int uiColour )
	{
		m_pForegroundSurface->drawTriangle( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, iVirtualX3, iVirtualY3, uiColour );
	}
	void drawBackgroundTriangle(
		int iVirtualX1, int iVirtualY1,
		int iVirtualX2, int iVirtualY2,
		int iVirtualX3, int iVirtualY3,
		unsigned int uiColour )
	{
		m_pBackgroundSurface->drawTriangle( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, iVirtualX3, iVirtualY3, uiColour );
	}
	void drawForegroundRectangle(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pForegroundSurface->drawRectangle( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawBackgroundRectangle(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pBackgroundSurface->drawRectangle( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawForegroundOval(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pForegroundSurface->drawOval( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawBackgroundOval(int iVirtualX1, int iVirtualY1, int iVirtualX2, int iVirtualY2, unsigned int uiColour)
	{
		m_pBackgroundSurface->drawOval( iVirtualX1, iVirtualY1, iVirtualX2, iVirtualY2, uiColour );
	}
	void drawForegroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4, unsigned int uiColour )
	{
		double pXArray[4] = { fX1, fX2, fX3, fX4 };
		double pYArray[4] = { fY1, fY2, fY3, fY4 };
		m_pForegroundSurface->drawPolygon( 4, pXArray, pYArray, uiColour );
	}
	void drawForegroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, unsigned int uiColour )
	{
		double pXArray[5] = { fX1, fX2, fX3, fX4, fX5 };
		double pYArray[5] = { fY1, fY2, fY3, fY4, fY5 };
		m_pForegroundSurface->drawPolygon( 5, pXArray, pYArray, uiColour );
	}
	void drawForegroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6, unsigned int uiColour )
	{
		double pXArray[6] = { fX1, fX2, fX3, fX4, fX5, fX6 };
		double pYArray[6] = { fY1, fY2, fY3, fY4, fY5, fY6 };
		m_pForegroundSurface->drawPolygon( 6, pXArray, pYArray, uiColour );
	}
	void drawForegroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6,
		double fX7, double fY7, unsigned int uiColour )
	{
		double pXArray[7] = { fX1, fX2, fX3, fX4, fX5, fX6, fX7 };
		double pYArray[7] = { fY1, fY2, fY3, fY4, fY5, fY6, fY7 };
		m_pForegroundSurface->drawPolygon( 7, pXArray, pYArray, uiColour );
	}
	void drawForegroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6,
		double fX7, double fY7, double fX8, double fY8, unsigned int uiColour )
	{
		double pXArray[8] = { fX1, fX2, fX3, fX4, fX5, fX6, fX7, fX8 };
		double pYArray[8] = { fY1, fY2, fY3, fY4, fY5, fY6, fY7, fY8 };
		m_pForegroundSurface->drawPolygon( 8, pXArray, pYArray, uiColour );
	}
	void drawForegroundPolygon( int iPoints, double* pXArray, double* pYArray, unsigned int uiColour )
	{
		m_pForegroundSurface->drawPolygon( iPoints, pXArray, pYArray, uiColour );
	}
	void drawForegroundString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont = NULL)
	{
		m_pForegroundSurface->drawScalableString(iX, iY, pText, uiColour, pFont);
	}
	void drawBackgroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4, unsigned int uiColour )
	{
		double pXArray[4] = { fX1, fX2, fX3, fX4 };
		double pYArray[4] = { fY1, fY2, fY3, fY4 };
		m_pBackgroundSurface->drawPolygon( 4, pXArray, pYArray, uiColour );
	}
	void drawBackgroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, unsigned int uiColour )
	{
		double pXArray[5] = { fX1, fX2, fX3, fX4, fX5 };
		double pYArray[5] = { fY1, fY2, fY3, fY4, fY5 };
		m_pBackgroundSurface->drawPolygon( 5, pXArray, pYArray, uiColour );
	}
	void drawBackgroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6, unsigned int uiColour )
	{
		double pXArray[6] = { fX1, fX2, fX3, fX4, fX5, fX6 };
		double pYArray[6] = { fY1, fY2, fY3, fY4, fY5, fY6 };
		m_pBackgroundSurface->drawPolygon( 6, pXArray, pYArray, uiColour );
	}
	void drawBackgroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6,
		double fX7, double fY7, unsigned int uiColour )
	{
		double pXArray[7] = { fX1, fX2, fX3, fX4, fX5, fX6, fX7 };
		double pYArray[7] = { fY1, fY2, fY3, fY4, fY5, fY6, fY7 };
		m_pBackgroundSurface->drawPolygon( 7, pXArray, pYArray, uiColour );
	}
	void drawBackgroundPolygon( double fX1, double fY1, double fX2, double fY2,
		double fX3, double fY3, double fX4, double fY4,
		double fX5, double fY5, double fX6, double fY6,
		double fX7, double fY7, double fX8, double fY8, unsigned int uiColour )
	{
		double pXArray[8] = { fX1, fX2, fX3, fX4, fX5, fX6, fX7, fX8 };
		double pYArray[8] = { fY1, fY2, fY3, fY4, fY5, fY6, fY7, fY8 };
		m_pBackgroundSurface->drawPolygon( 8, pXArray, pYArray, uiColour );
	}
	void drawBackgroundPolygon( int iPoints, double* pXArray, double* pYArray, unsigned int uiColour )
	{
		m_pBackgroundSurface->drawPolygon( iPoints, pXArray, pYArray, uiColour );
	}
	void drawBackgroundString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont = NULL )
	{
		m_pBackgroundSurface->drawScalableString( iX, iY, pText, uiColour, pFont );
	}
	inline void rawSetForegroundPixel(int iRealX, int iRealY, unsigned int uiColour)
	{
		m_pForegroundSurface->rawSetPixel(iRealX, iRealY, uiColour);
	}
	inline void rawSetBackgroundPixel(int iRealX, int iRealY, unsigned int uiColour)
	{
		m_pBackgroundSurface->rawSetPixel(iRealX, iRealY, uiColour);
	}
	inline unsigned int rawGetForegroundPixel(int iRealPixelX, int iRealPixelY) const
	{
		return m_pForegroundSurface->rawGetPixel(iRealPixelX, iRealPixelY);
	}
	inline unsigned int rawGetBackgroundPixel(int iRealPixelX, int iRealPixelY) const
	{
		return m_pBackgroundSurface->rawGetPixel(iRealPixelX, iRealPixelY);
	}
	static int symbolToKeycode(int iSym)
	{
		if (iSym <= SDL12_SDLK_NORMAL)
			return iSym;
		switch (iSym)
		{
		case SDLK_UP: return SDL12_SDLK_NORMAL + 1;
		case SDLK_DOWN: return SDL12_SDLK_NORMAL + 2;
		case SDLK_LEFT: return SDL12_SDLK_NORMAL + 3;
		case SDLK_RIGHT: return SDL12_SDLK_NORMAL + 4;
		case SDLK_F1: return SDL12_SDLK_NORMAL + 5;
		case SDLK_F2: return SDL12_SDLK_NORMAL + 6;
		case SDLK_F3: return SDL12_SDLK_NORMAL + 7;
		case SDLK_F4: return SDL12_SDLK_NORMAL + 8;
		case SDLK_F5: return SDL12_SDLK_NORMAL + 9;
		case SDLK_F6: return SDL12_SDLK_NORMAL + 10;
		case SDLK_F7: return SDL12_SDLK_NORMAL + 11;
		case SDLK_F8: return SDL12_SDLK_NORMAL + 12;
		case SDLK_F9: return SDL12_SDLK_NORMAL + 13;
		case SDLK_F10: return SDL12_SDLK_NORMAL + 14;
		case SDLK_F11: return SDL12_SDLK_NORMAL + 15;
		case SDLK_F12: return SDL12_SDLK_NORMAL + 16;
		case SDLK_PRINTSCREEN: return SDL12_SDLK_NORMAL + 17;
		case SDLK_SCROLLLOCK: return SDL12_SDLK_NORMAL + 18;
		case SDLK_PAUSE: return SDL12_SDLK_NORMAL + 19;
		case SDLK_INSERT: return SDL12_SDLK_NORMAL + 20;
		case SDLK_HOME: return SDL12_SDLK_NORMAL + 21;
		case SDLK_PAGEUP: return SDL12_SDLK_NORMAL + 22;
		case SDLK_DELETE: return SDL12_SDLK_NORMAL + 23;
		case SDLK_END: return SDL12_SDLK_NORMAL + 24;
		case SDLK_PAGEDOWN: return SDL12_SDLK_NORMAL + 25;
		case SDLK_RETURN: return SDL12_SDLK_NORMAL + 26;
		case SDLK_BACKSPACE: return SDL12_SDLK_NORMAL + 27;
		case SDLK_ESCAPE: return SDL12_SDLK_NORMAL + 28;
		case SDLK_TAB: return SDL12_SDLK_NORMAL + 29;
		case SDLK_SPACE: return SDL12_SDLK_NORMAL + 30;
		case SDLK_CAPSLOCK: return SDL12_SDLK_NORMAL + 31;
		case SDLK_NUMLOCKCLEAR: return SDL12_SDLK_NORMAL + 32;
		case SDLK_KP_DIVIDE: return SDL12_SDLK_NORMAL + 33;
		case SDLK_KP_MULTIPLY: return SDL12_SDLK_NORMAL + 34;
		case SDLK_KP_MINUS: return SDL12_SDLK_NORMAL + 35;
		case SDLK_KP_PLUS: return SDL12_SDLK_NORMAL + 36;
		case SDLK_KP_ENTER: return SDL12_SDLK_NORMAL + 37;
		case SDLK_LCTRL: return SDL12_SDLK_NORMAL + 38;
		case SDLK_LSHIFT: return SDL12_SDLK_NORMAL + 39;
		case SDLK_LALT: return SDL12_SDLK_NORMAL + 40;
		case SDLK_LGUI: return SDL12_SDLK_NORMAL + 41;
		case SDLK_RCTRL: return SDL12_SDLK_NORMAL + 42;
		case SDLK_RSHIFT: return SDL12_SDLK_NORMAL + 43;
		case SDLK_RALT: return SDL12_SDLK_NORMAL + 44;
		case SDLK_RGUI: return SDL12_SDLK_NORMAL + 45;
		}
		return 0; 
	}
	void redrawDisplay()
	{
		m_bTotalRedraw = true;
		m_bNeedsRedraw = true;
	}
	void redrawRectangle(int virtualLeft, int virtualTop, int virtualWidth, int virtualHeight)
	{
		int xScale = convertVirtualPixelToClickedXPosition(1) - convertVirtualPixelToClickedXPosition(0);
		if (xScale < 1) xScale = 1;
		int yScale = convertVirtualPixelToClickedYPosition(1) - convertVirtualPixelToClickedYPosition(0);
		if (yScale < 1) yScale = 1;
		if (virtualLeft < m_iRedrawVirtualLeft)
		{
			m_iRedrawVirtualLeft = virtualLeft - xScale;
			m_iRedrawRealLeft = this->convertVirtualPixelToClickedXPosition(m_iRedrawVirtualLeft);
		}
		if ( virtualTop < m_iRedrawVirtualTop)
		{
			m_iRedrawVirtualTop = virtualTop - yScale;
			m_iRedrawRealTop = convertVirtualPixelToClickedYPosition(m_iRedrawVirtualTop);
		}
		if ((virtualLeft + virtualWidth) > m_iRedrawVirtualRight)
		{
			m_iRedrawVirtualRight = virtualLeft + virtualWidth + xScale;
			m_iRedrawRealRight = convertVirtualPixelToClickedXPosition(m_iRedrawVirtualRight);
		}
		if ((virtualTop + virtualHeight) > m_iRedrawVirtualBottom)
		{
			m_iRedrawVirtualBottom = virtualTop + virtualHeight + yScale;
			m_iRedrawRealBottom = this->convertVirtualPixelToClickedYPosition(m_iRedrawVirtualBottom);
		}
		m_bNeedsRedraw = true; 
	}
	int getRedrawAllScreen() { return m_bTotalRedraw; }
	int getRedrawRectVirtualLeft() { return m_iRedrawVirtualLeft; }
	int getRedrawRectVirtualTop() { return m_iRedrawVirtualTop; }
	int getRedrawRectVirtualRight() { return m_iRedrawVirtualRight; }
	int getRedrawRectVirtualBottom() { return m_iRedrawVirtualBottom; }
	int getRedrawRectRealLeft() { return m_iRedrawRealLeft; }
	int getRedrawRectRealTop() { return m_iRedrawRealTop; }
	int getRedrawRectRealRight() { return m_iRedrawRealRight; }
	int getRedrawRectRealBottom() { return m_iRedrawRealBottom; }
	int convertClickedToVirtualPixelXPosition(int iRealX)
	{
		return m_pForegroundSurface->convertRealToVirtualXPosition(iRealX);
	}
	int convertClickedToVirtualPixelYPosition(int iRealY)
	{
		return m_pForegroundSurface->convertRealToVirtualYPosition(iRealY);
	}
	int convertVirtualPixelToClickedXPosition(int iVirtualX)
	{
		return m_pForegroundSurface->convertVirtualToRealXPosition(iVirtualX);
	}
	int convertVirtualPixelToClickedYPosition(int iVirtualY)
	{
		return m_pForegroundSurface->convertVirtualToRealYPosition(iVirtualY);
	}
	virtual bool filter(DrawingSurface* surface, int& xReal, int& yReal, unsigned int& uiColour, bool setting)
	{
		if (xReal < 0 || xReal >= this->getWindowWidth() ||
			yReal < 0 || yReal >= this->getWindowHeight())
			return false;
		if ( m_bNeedsRedraw && !m_bTotalRedraw )
		{
			if (xReal < m_iRedrawRealLeft || xReal > m_iRedrawRealRight || yReal < m_iRedrawRealTop || yReal > m_iRedrawRealBottom)
				return false;
		}
		return true;
	}
protected:
	bool m_bTotalRedraw;
	int m_iRedrawVirtualLeft;
	int m_iRedrawVirtualTop;
	int m_iRedrawVirtualRight;
	int m_iRedrawVirtualBottom;
	int m_iRedrawRealLeft;
	int m_iRedrawRealTop;
	int m_iRedrawRealRight;
	int m_iRedrawRealBottom;
public:
	inline int getRawTime() const 
	{ 
		return m_iTick; 
	}
	virtual int getModifiedTime() const 
	{ 
		if ( m_iPaused >= 0)
			return (m_iPaused- m_iTimeOffset); 
		return m_iTick - m_iTimeOffset; 
	}
	void pause()
	{
		m_iPaused = m_iTick;
		redrawDisplay();
	}
	void unpause()
	{
		m_iTimeOffset += m_iTick - m_iPaused; 
		m_iPaused = -1; 
		redrawDisplay();
	}
	bool isPaused() 
	{ 
		return m_iPaused != -1; 
	}
	void setTimeToAct(int iDelay) { m_iNextTickToActOn = m_iTick + iDelay; }
	inline bool isTimeToAct() const { return m_iTick >= m_iNextTickToActOn; }
	inline bool isTimeToActWithSleep() const
	{
		if (m_iTick >= m_iNextTickToActOn)
			return true;
		if (m_iNextTickToActOn - m_iTick >= 9)
			SDL_Delay(9);
		return m_iTick >= m_iNextTickToActOn;
	}
protected:
	int m_iTick;
	int m_iTimeOffset;
	int m_iNextTickToActOn;
	int m_iPaused;
	int m_iDefaultUpdatePeriod;
protected:
	int m_iExitWithCode;
	bool *m_pKeyStatus;
	int m_iWindowWidth;
	int m_iWindowHeight;
	bool m_bNeedsRedraw;
	int m_iMouseXClickedDown;
	int m_iMouseYClickedDown;
	int m_iMouseXClickedUp;
	int m_iMouseYClickedUp;
	int m_iCurrentMouseX;
	int m_iCurrentMouseY;
	int m_iCurrentButtonStates;
public:
	virtual int virtInitialiseObjects();
public:
	virtual void drawAllObjects();
	virtual void updateAllObjects(int iCurrentTime);
public:
	SimpleImage loadImage(std::string imageURL, bool loadPermanently = false)
	{
		return ImageManager::get()->getImagebyURL( imageURL, true, loadPermanently );
	}
public:
	Font * getDefaultFont() const { return m_pDefaultFont; }
	Font* getFont(const char* szFontName, int iFontSize)
	{
		return m_oFontManager.getFont(szFontName, iFontSize);
	}
private:
	FontManager m_oFontManager;
	Font* m_pDefaultFont;
protected:
	int m_bBlockWaitingForEvents;
	SDL_Window *m_pSDL2Window = nullptr;
	SDL_Renderer *m_pSDL2Renderer = nullptr;
	SDL_Texture *m_pSDL2Texture = nullptr;
protected:
	DrawingSurface m_oTheForegroundSurface;
	DrawingSurface m_oTheBackgroundSurface;
	DrawingSurface* m_pForegroundSurface;
	DrawingSurface* m_pBackgroundSurface;
};
#endif
