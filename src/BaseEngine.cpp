#include "header.h"
#if defined(_MSC_VER)
#include <SDL_syswm.h>
#endif
#include <cstdio>
#include <math.h>	
#include "BaseEngine.h"
#include "DisplayableObject.h"
extern "C" void mydebug()
{
	puts("Ended normally (output from mydebug() function)");
}
BaseEngine::BaseEngine()
	: m_pKeyStatus(NULL)
	, m_iExitWithCode(-1)
	, m_iTick(0)
	, m_iNextTickToActOn(0)
	, m_pDefaultFont(NULL)
	, m_iMouseXClickedDown(0)
	, m_iMouseYClickedDown(0)
	, m_iMouseXClickedUp(0)
	, m_iMouseYClickedUp(0)
	, m_iCurrentMouseX(0)
	, m_iCurrentMouseY(0)
	, m_iCurrentButtonStates(0)
	, m_iTimeOffset(0)
	, m_oTheForegroundSurface(this)
	, m_oTheBackgroundSurface(this)
	, m_pForegroundSurface(nullptr)
	, m_pBackgroundSurface(nullptr)
	, m_iPaused(-1)
	, m_bNotifyObjectsAboutKeys(false)
	, m_bNotifyObjectsAboutMouse(false)
	, m_bNotifyTopObjectAboutMouse(false)
	, m_bNotifyBottomObjectAboutMouse(false)
	, m_bBlockWaitingForEvents(false) 
	, m_bNeedsRedraw(true)
	, m_bTotalRedraw(true)
	, m_iRedrawVirtualLeft(INT_MAX / 2)
	, m_iRedrawVirtualTop(INT_MAX / 2)
	, m_iRedrawVirtualRight(-INT_MAX / 2)
	, m_iRedrawVirtualBottom(-INT_MAX / 2)
	, m_iRedrawRealLeft(INT_MAX / 2)
	, m_iRedrawRealTop(INT_MAX / 2)
	, m_iRedrawRealRight(-INT_MAX / 2)
	, m_iRedrawRealBottom(-INT_MAX / 2)
	, m_iDefaultUpdatePeriod(10)
{
	m_pForegroundSurface = &m_oTheForegroundSurface;
	m_pBackgroundSurface = &m_oTheBackgroundSurface;
}
BaseEngine::~BaseEngine(void)
{
    SDL_DestroyTexture(m_pSDL2Texture);
    SDL_DestroyRenderer(m_pSDL2Renderer);
    SDL_DestroyWindow(m_pSDL2Window);
}
void BaseEngine::virtCreateWindows(const char* szCaption)
{
	m_pSDL2Window = SDL_CreateWindow(szCaption,
		10, 40, 
		m_iWindowWidth, m_iWindowHeight,
		0); 
	m_pSDL2Renderer = SDL_CreateRenderer(m_pSDL2Window, -1, 0);
	m_pSDL2Texture = SDL_CreateTexture(m_pSDL2Renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, m_iWindowWidth, m_iWindowHeight);
}
void BaseEngine::virtCreateSurfaces()
{
	m_oTheForegroundSurface.createSurface(m_iWindowWidth, m_iWindowHeight);
	m_oTheBackgroundSurface.createSurface(m_iWindowWidth, m_iWindowHeight);
}
int BaseEngine::initialise(const char* szCaption, int iWindowWidth, int iWindowHeight, const char* szFontName, int iFontSize)
{
	m_iWindowWidth = iWindowWidth;
	m_iWindowHeight = iWindowHeight;
	if (SDL_Init(SDL_INIT_VIDEO) < 0) 
	{
		fprintf(stderr, "Unable to init SDL: %s\n", SDL_GetError());
		return 1;
	}
	atexit(mydebug);
	atexit(SDL_Quit);
	TTF_Init();
	atexit(TTF_Quit);
	m_oFontManager.loadFonts();
	if ( ( szFontName != NULL ) && ( strlen(szFontName) > 0 ) )
		m_pDefaultFont = m_oFontManager.getFont( szFontName, iFontSize );
	virtCreateWindows(szCaption);
	virtCreateSurfaces();
	m_pKeyStatus = new bool[1 + SDL12_SDLK_LAST];
	memset( m_pKeyStatus,0,sizeof( bool )*(1 + SDL12_SDLK_LAST) );
	virtInitialise();
	return 0; 
}
int BaseEngine::virtInitialise()
{
	m_pBackgroundSurface->mySDLLockSurface();
	virtSetupBackgroundBuffer();
	m_pBackgroundSurface->mySDLUnlockSurface();
	virtInitialiseObjects();
	return 0; 
}
int BaseEngine::virtInitialiseObjects()
{
	drawableObjectsChanged();
	destroyOldObjects(true);
	return 0;
}
bool BaseEngine::handleEvent(SDL_Event* pEvent)
{
	bool bObjectHandledClick = false;
	static bool firstClick = true;
	if (firstClick && (pEvent->type == SDL_MOUSEBUTTONDOWN) )
	{
		firstClick = false;
		if ( (pEvent->button.x == 0) && (pEvent->button.y == 0) )
			return true; 
	}
	switch (pEvent->type)
	{
	case SDL_KEYDOWN:
		m_pKeyStatus[symbolToKeycode(pEvent->key.keysym.sym)] = true;
		virtKeyDown(pEvent->key.keysym.sym);
		if (m_bNotifyObjectsAboutKeys)
			std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtKeyDown(pEvent->key.keysym.sym); });
		break;
	case SDL_KEYUP:
		m_pKeyStatus[symbolToKeycode(pEvent->key.keysym.sym)] = false;
		virtKeyUp(pEvent->key.keysym.sym);
		if (m_bNotifyObjectsAboutKeys)
			std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtKeyUp(pEvent->key.keysym.sym); });
		break;
	case SDL_MOUSEMOTION:
		m_iCurrentMouseX = m_pForegroundSurface->convertRealToVirtualXPosition(pEvent->motion.x);
		m_iCurrentMouseY = m_pForegroundSurface->convertRealToVirtualYPosition(pEvent->motion.y);
		virtMouseMoved(m_iCurrentMouseX, m_iCurrentMouseY);
		if (m_bNotifyObjectsAboutMouse)
			std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtMouseMoved(m_iCurrentMouseX, m_iCurrentMouseY); });
		break;
	case SDL_MOUSEBUTTONDOWN:
		virtRealMouseDown(pEvent->button.button, pEvent->button.x, pEvent->button.y);
		m_iMouseXClickedDown = m_pForegroundSurface->convertRealToVirtualXPosition(pEvent->button.x);
		m_iMouseYClickedDown = m_pForegroundSurface->convertRealToVirtualYPosition(pEvent->button.y);
		virtMouseDown(pEvent->button.button, m_iMouseXClickedDown, m_iMouseYClickedDown);
		if (m_bNotifyObjectsAboutMouse)
			std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtMouseDown(pEvent->button.button, m_iMouseXClickedDown, m_iMouseYClickedDown); });
		if (m_bNotifyBottomObjectAboutMouse)
		{
			for (int i = 0; i < m_vecDisplayableObjects.size(); i++)
				if (m_vecDisplayableObjects[i] != nullptr
					&& m_vecDisplayableObjects[i]->virtSingleItemMouseDown(pEvent->button.button, m_iMouseXClickedDown, m_iMouseYClickedDown))
				{
					bObjectHandledClick = true;
					break; 
				}
		}
		if (m_bNotifyTopObjectAboutMouse)
		{
			for (int i = m_vecDisplayableObjects.size() - 1; i >= 0; i--)
				if (m_vecDisplayableObjects[i] != nullptr
					&& m_vecDisplayableObjects[i]->virtSingleItemMouseDown(pEvent->button.button, m_iMouseXClickedDown, m_iMouseYClickedDown))
				{
					bObjectHandledClick = true;
					break; 
				}
		}
		if (!bObjectHandledClick)
		{ 
			virtBackgroundMouseDown(pEvent->button.button, pEvent->button.x, pEvent->button.y, m_iMouseXClickedDown, m_iMouseYClickedDown);
		}
		break;
	case SDL_MOUSEBUTTONUP:
		virtRealMouseUp(pEvent->button.button, pEvent->button.x, pEvent->button.y);
		m_iMouseXClickedUp = m_pForegroundSurface->convertRealToVirtualXPosition(pEvent->button.x);
		m_iMouseYClickedUp = m_pForegroundSurface->convertRealToVirtualYPosition(pEvent->button.y);
		virtMouseUp(pEvent->button.button, m_iMouseXClickedUp, m_iMouseYClickedUp);
		if (m_bNotifyObjectsAboutMouse)
			std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtMouseUp(pEvent->button.button, m_iMouseXClickedUp, m_iMouseYClickedUp); });
		break;
	case SDL_MOUSEWHEEL:
		virtMouseWheel(pEvent->wheel.x, pEvent->wheel.y, pEvent->wheel.which, pEvent->wheel.timestamp);
		break;
	case SDL_FINGERMOTION:
	case SDL_FINGERDOWN:
	case SDL_FINGERUP:
		virtTouchEvent(pEvent->tfinger.type, pEvent->tfinger.timestamp, pEvent->tfinger.touchId, pEvent->tfinger.fingerId, pEvent->tfinger.x, pEvent->tfinger.y, pEvent->tfinger.dx, pEvent->tfinger.dy, pEvent->tfinger.pressure);
		break;
	case SDL_QUIT:
		return false;
	}
	return true;
}
int BaseEngine::mainLoop(void)
{
    SDL_Event event;
	int iKeyCode;
	while (m_iExitWithCode==-1)
	{
		virtMainLoopStartIteration();
		if (m_bBlockWaitingForEvents) 
		{ 
			if (SDL_WaitEvent(&event))
				if (!handleEvent(&event))
					return 0;
		}
		while (SDL_PollEvent(&event))
			if (!handleEvent(&event))
				return 0;
		virtMainLoopPreUpdate();
		m_iTick = SDL_GetTicks();
		if (virtCheckForUpdateTime()) 
		{
			virtMainLoopDoBeforeUpdate();
			updateAllObjects(getModifiedTime());
			virtMainLoopDoAfterUpdate();
		}
		virtMainLoopPostUpdate();
		virtRenderScreen();
	}
	return 0;
}
bool BaseEngine::virtCheckForUpdateTime(void)
{
	if ( m_iDefaultUpdatePeriod < 8) 
		m_iDefaultUpdatePeriod = 8;
	if (this->isTimeToAct())
	{
		this->setTimeToAct(m_iDefaultUpdatePeriod); 
		return true;
	}
	else
	{
		return false; 
	}
}
void BaseEngine::virtRenderScreen(void)
{
	if ( !m_bNeedsRedraw )
		return;
	m_pForegroundSurface->mySDLLockSurface();
	m_pBackgroundSurface->mySDLLockSurface();
	if (m_bTotalRedraw)
		copyAllBackgroundBuffer();
	else 
	{ 
		this->copyBackgroundPixels(m_iRedrawRealLeft, m_iRedrawRealTop, m_iRedrawRealRight - m_iRedrawRealLeft, m_iRedrawRealBottom - m_iRedrawRealTop);
	}
	virtPreDraw();
	virtDrawStringsUnderneath();	
	drawAllObjects();
	virtDrawStringsOnTop();
	virtPostDraw();
	m_pBackgroundSurface->mySDLUnlockSurface();
	m_pForegroundSurface->mySDLUnlockSurface();
	m_pForegroundSurface->mySDLUpdateTexture(m_pSDL2Texture);
	SDL_RenderCopy( m_pSDL2Renderer,m_pSDL2Texture,NULL,NULL );
	SDL_RenderPresent( m_pSDL2Renderer );
	m_bNeedsRedraw = false;
	m_bTotalRedraw = false;
	m_iRedrawVirtualLeft = 0xffffff;
	m_iRedrawRealLeft = 0xffffff;
	m_iRedrawVirtualTop = 0xffffff;
	m_iRedrawRealTop = 0xffffff;
	m_iRedrawVirtualRight = -0xffffff;
	m_iRedrawRealRight = -0xffffff;
	m_iRedrawVirtualBottom = -0xffffff;
	m_iRedrawRealBottom = -0xffffff;
}
void BaseEngine::deinitialise(void)
{
	virtCleanUp();
	delete[] m_pKeyStatus;
}
void BaseEngine::virtCleanUp(void)
{
}
bool BaseEngine::isKeyPressed(int iKeyCode) const
{
	return m_pKeyStatus[symbolToKeycode(iKeyCode)];
}
void BaseEngine::virtKeyUp(int iKeyCode)
{
}
void BaseEngine::virtKeyDown( int iKeyCode )
{
}
void BaseEngine::virtMouseMoved( int iX, int iY )
{
}
void BaseEngine::virtMouseDown( int iButton, int iX, int iY )
{
}
void BaseEngine::virtMouseUp( int iButton, int iX, int iY )
{
}
void BaseEngine::virtSetupBackgroundBuffer()
{
	fillBackground( 0xffff00 );
}
void BaseEngine::virtDrawStringsUnderneath()
{
}
void BaseEngine::virtDrawStringsOnTop()
{
}
void BaseEngine::drawAllObjects()
{
	for (auto it = m_vecDisplayableObjects.begin(); it != m_vecDisplayableObjects.end(); it++)
		if (*it) 
			(*it)->setHasActed(false);
	bool finished = false;
	while (!finished)
	{
		m_bDrawableObjectsChanged = false; 
		finished = true;
		for (auto it = m_vecDisplayableObjects.begin(); it != m_vecDisplayableObjects.end(); it++)
		{
			if (*it)
			{
				if (!(*it)->getHasActed())
				{
					(*it)->setHasActed(true);
					(*it)->virtDraw();
				}
				if (m_bDrawableObjectsChanged)
				{
					finished = false;
					break; 
				}
			}
		}
	}
}
void BaseEngine::updateAllObjects(int iCurrentTime)
{
	for (auto it = m_vecDisplayableObjects.begin(); it != m_vecDisplayableObjects.end(); it++)
		if (*it) 
			(*it)->setHasActed(false);
	bool finished = false;
	while (!finished)
	{
		m_bDrawableObjectsChanged = false; 
		finished = true;
		for (auto it = m_vecDisplayableObjects.begin(); it != m_vecDisplayableObjects.end(); it++)
		{
			if (*it)
			{
				if (!(*it)->getHasActed())
				{
					(*it)->setHasActed(true);
					(*it)->virtDoUpdate(iCurrentTime);
				}
				if (m_bDrawableObjectsChanged)
				{
					finished = false;
					break; 
				}
			}
		}
	}
}
unsigned int BaseEngine::getColour(int iColourIndex) const
{
	switch ( iColourIndex )
	{
	case 0: return 0x000000;
	case 1: return 0xff0000;
	case 2: return 0x00ff00;
	case 3: return 0x0000ff;
	case 4: return 0xff00ff;
	case 5: return 0xffff00;
	case 6: return 0x00ffff;
	case 7: return 0xffffff;
	case 8:	return 0xffc0c0;
	case 9: return 0xc0ffc0;
	case 10: return 0xc0c0ff;
	case 11: return 0xc00000;
	case 12: return 0x00c000;
	case 13: return 0x0000c0;
	case 14: return 0xc000c0;
	case 15: return 0xc0c000;
	case 16: return 0x00c0c0;
	case 17: return 0xc0c0c0;
	case 18: return 0xff8080;
	case 19: return 0x80ff80;
	case 20: return 0x8080ff;
	case 21: return 0x800000;
	case 22: return 0x008000;
	case 23: return 0x000080;
	case 24: return 0x800080;
	case 25: return 0x808000;
	case 26: return 0x008080;
	case 27: return 0x808080;
	case 28: return 0xc08080;
	case 29: return 0x80c080;
	case 30: return 0x8080c0;
	case 31: return 0x400000;
	case 32: return 0x004000;
	case 33: return 0x000040;
	case 34: return 0x400040;
	case 35: return 0x404000;
	case 36: return 0x004040;
	case 37: return 0x404040;
	case 38: return 0xc04040;
	case 39: return 0x40c040;
	case 40: return 0x4040c0;
	}
	return 0xcccccc; 
}
