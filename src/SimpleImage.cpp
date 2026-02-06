#include "header.h"
#include "ImageManager.h"
#include "DrawingSurface.h"
#include "SimpleImage.h"
#include "BaseEngine.h"
#include "ImagePixelMapping.h"
ImageManager* ImageManager::g_pManager = nullptr;
static CroppedImagePixelMapping nullMapping;
SimpleImage::SimpleImage()
	: theData(nullptr)
	, m_pRescaleSurface(nullptr)
	, m_iTransparencyColour(-1)
{
}
SimpleImage::SimpleImage(std::shared_ptr<RawImageData> theData)
	: theData(theData)
	, m_pRescaleSurface(nullptr)
	, m_iTransparencyColour(-1)
{
}
bool SimpleImage::exists() const { return theData != nullptr; }
bool SimpleImage::adjustXYWidthHeight( DrawingSurface* pTarget,
	int& iXSource, int& iYSource,
	int& iXTargetVirtual, int& iYTargetVirtual,
	int& iSourceWidth, int& iSourceHeight) 
{
#if 1
	int iXTargetReal = pTarget->convertVirtualToRealXPosition(iXTargetVirtual);
	int iYTargetReal = pTarget->convertVirtualToRealYPosition(iYTargetVirtual);
#if RESTRICT_TO_REDRAW_WINDOW
	int minTargetX = pTarget->getRealRedrawMinX(); 
	int maxTargetX = pTarget->getRealRedrawMaxX(); 
#else
	int minTargetX = 0;
	int maxTargetX = pTarget->getSurfaceWidth();
#endif
	int currentRHS = iXTargetReal +  pTarget->convertVirtualToRealXPosition( iSourceWidth ) - pTarget->convertVirtualToRealXPosition(0);
	if (currentRHS < minTargetX ) 
		return false;
	if (iXTargetReal >= maxTargetX ) 
		return false;
#if RESTRICT_TO_REDRAW_WINDOW
	int minTargetY = pTarget->getRealRedrawMinY();
	int maxTargetY = pTarget->getRealRedrawMaxY(); 
#else
	int minTargetY = 0;
	int maxTargetY = pTarget->getSurfaceHeight();
#endif
	int currentBottom = iYTargetReal + pTarget->convertVirtualToRealYPosition(iSourceHeight) - pTarget->convertVirtualToRealYPosition(0);
	if (currentBottom < minTargetY) 
		return false;
	if (iYTargetReal >= maxTargetY) 
		return false;
	if (iXTargetReal < minTargetX) 
	{
		int iRealTrim = minTargetX - iXTargetReal;
		int iVirtualTrim = pTarget->convertRealToVirtualXPosition(minTargetX) - pTarget->convertRealToVirtualXPosition(iXTargetReal);
		iXTargetVirtual += iVirtualTrim;
		iXSource += iVirtualTrim;
		iSourceWidth -= iVirtualTrim;
	}
	if (currentRHS > maxTargetX) 
	{
		int iRealTrim = currentRHS - maxTargetX;
		int iVirtualTrim = pTarget->convertRealToVirtualXPosition(currentRHS) - pTarget->convertRealToVirtualXPosition(maxTargetX);
		iSourceWidth -= iVirtualTrim;
	}
	if (iYTargetReal < minTargetY) 
	{
		int iRealTrim = minTargetY - iYTargetReal;
		int iVirtualTrim = pTarget->convertRealToVirtualYPosition(minTargetY)
					- pTarget->convertRealToVirtualYPosition(iYTargetReal);
		iYTargetVirtual += iVirtualTrim;
		iYSource += iVirtualTrim;
		iSourceHeight -= iVirtualTrim;
	}
	if (currentBottom > maxTargetY) 
	{
		int iRealTrim = currentBottom - maxTargetY;
		int iVirtualTrim = pTarget->convertRealToVirtualYPosition(currentBottom)
					- pTarget->convertRealToVirtualYPosition(maxTargetY);
		iSourceHeight -= iVirtualTrim;
	}
#endif
	return true; 
}
void SimpleImage::renderImage( DrawingSurface* pTarget, 
							int iXSource, int iYSource, 
							int iXTarget, int iYTarget, 
							int iWidth, int iHeight ) const
{
	if (!adjustXYWidthHeight(pTarget, iXSource, iYSource, iXTarget, iYTarget, iWidth, iHeight))
		return; 
	int iXS, iYS = iYSource, iXT, iYT = iYTarget;
	for ( int iYOffset = 0 ; iYOffset < iHeight ; iYOffset++ )
	{
		iXS = iXSource; 
		iXT = iXTarget;
		for ( int iXOffset = 0 ; iXOffset < iWidth ; iXOffset++ )
		{
			if ( ( m_iTransparencyColour == -1 ) || (theData->getRawPixelColour(iXS, iYS) != m_iTransparencyColour) )
				pTarget->setPixel(iXT, iYT, theData->getRawPixelColour(iXS, iYS));
			iXS++;
			iXT++;
		}
		iYS++; 
		iYT++;
	}
}
void SimpleImage::renderImageWithMask(DrawingSurface* pTarget,
	int iXSource, int iYSource,
	int iXTarget, int iYTarget,
	int iWidth, int iHeight,
	int iMaskColor ) const
{
	if (!adjustXYWidthHeight(pTarget, iXSource, iYSource, iXTarget, iYTarget, iWidth, iHeight))
		return; 
	if (iMaskColor == -1)
	{ 
		iMaskColor = theData->getRawPixelColour(theData->getWidth() - 1, theData->getHeight() - 1);
	}
	int iXS, iYS = iYSource, iXT, iYT = iYTarget;
	for ( int iYOffset = 0 ; iYOffset < iHeight ; iYOffset++ )
	{
		iXS = iXSource; 
		iXT = iXTarget;
		for ( int iXOffset = 0 ; iXOffset < iWidth ; iXOffset++ )
		{
			int iPixel = theData->getRawPixelColour(iXS, iYS);
			if ( iPixel != iMaskColor)
				pTarget->setPixel(iXT, iYT, iPixel);
			iXS++;
			iXT++;
		}
		iYS++; 
		iYT++;
	}
}
void SimpleImage::renderImageWithMaskAndTransparency(DrawingSurface* pTarget,
	int iXSource, int iYSource,
	int iXTarget, int iYTarget,
	int iWidth, int iHeight,
	int iMaskColour, int opacityPercentage) const
{
	if (!adjustXYWidthHeight(pTarget, iXSource, iYSource, iXTarget, iYTarget, iWidth, iHeight))
		return; 
	int iXS, iYS = iYSource, iXT, iYT = iYTarget;
	for (int iYOffset = 0; iYOffset < iHeight; iYOffset++)
	{
		iXS = iXSource;
		iXT = iXTarget;
		for (int iXOffset = 0; iXOffset < iWidth; iXOffset++)
		{
			int iPixel = theData->getRawPixelColour(iXS, iYS);
			if (iPixel != iMaskColour)
			{
				int iBackground = pTarget->rawGetPixel(iXT, iYT);
				int iR = (0xff & (iPixel >> 16)) * opacityPercentage + (0xff & (iBackground >> 16)) * (100 - opacityPercentage);
				int iG = (0xff & (iPixel >> 8)) * opacityPercentage + (0xff & (iBackground >> 8)) * (100 - opacityPercentage);
				int iB = (0xff & iPixel) * opacityPercentage + (0xff & iBackground) * (100 - opacityPercentage);
 				pTarget->setPixel(iXT, iYT, (((iR/100)&0xff)<<16) | (((iG/100) & 0xff) <<8) | ((iB/100)&0xff));
			}
			iXS++;
			iXT++;
		}
		iYS++;
		iYT++;
	}
}
void SimpleImage::renderImageBlit(BaseEngine* pEngine, DrawingSurface* pTarget,
	int iXDrawLocation, int iYDrawLocation, int iTargetWidth, int iTargetHeight,
	int iLeftInImage, int iTopInImage, int iWidthInImage, int iHeightInImage)
{
#if AVOID_BLIT
	renderImageWithMask( pTarget,
		iXDrawLocation, iYDrawLocation,
		iLeftInImage, iTopInImage,
		iWidthInImage, iHeightInImage);
#else
	int iRealX0 = pEngine->convertVirtualPixelToClickedXPosition(iXDrawLocation);
	int iRealY0 = pEngine->convertVirtualPixelToClickedYPosition(iYDrawLocation);
	int iRealX1 = pEngine->convertVirtualPixelToClickedXPosition(iXDrawLocation + iTargetWidth);
	int iRealY1 = pEngine->convertVirtualPixelToClickedYPosition(iYDrawLocation + iTargetHeight);
	if (iRealX1 < 0)
	{	
		return;
	}
	if (iRealY1 < 0)
	{	
		return;
	}
	if (iRealX0 >= pTarget->getSurfaceWidth())
	{	
		return;
	}
	if (iRealY0 >= pTarget->getSurfaceHeight())
	{	
		return;
	}
	::SDL_Rect rectSrc = { iLeftInImage, iTopInImage, iWidthInImage, iHeightInImage };
	::SDL_Rect rectDest = { iRealX0, iRealY0, iRealX1 - iRealX0, iRealY1 - iRealY0 };
	SDL_Surface* src = getTheData()->getSurface();
	SDL_Surface* dest = *pTarget;
	if ((iWidthInImage != (iRealX1 - iRealX0)) || (iHeightInImage != (iRealY1 - iRealY0)))
	{ 
		int newWidth = iRealX1 - iRealX0;
		int newHeight = iRealY1 - iRealY0;
		if ((m_pRescaleSurface == nullptr)
			|| (newWidth > m_pRescaleSurface->w)
			|| (newHeight > m_pRescaleSurface->h))
		{ 
			if (m_pRescaleSurface != nullptr)
				SDL_FreeSurface(m_pRescaleSurface);
			m_pRescaleSurface = SDL_CreateRGBSurface(0, newWidth, newHeight, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
		}
		else
		{
			memset(m_pRescaleSurface->pixels, 0, m_pRescaleSurface->h * m_pRescaleSurface->w * 4);
		}
		::SDL_Rect rectTemp = { 0, 0, newWidth, newHeight };
		::SDL_BlitScaled(src, &rectSrc, m_pRescaleSurface, &rectTemp);
		src = m_pRescaleSurface;
		rectSrc = rectTemp;
	}
	int minRedrawX = pTarget->getRealRedrawMinX();
	int maxRedrawX = pTarget->getRealRedrawMaxX();
	int minRedrawY = pTarget->getRealRedrawMinY();
	int maxRedrawY = pTarget->getRealRedrawMaxY();
	::SDL_Rect rectClip = { minRedrawX, minRedrawY, maxRedrawX - minRedrawX, maxRedrawY - minRedrawY };
	pTarget->mySDLTempUnlockSurface();
	::SDL_SetClipRect(dest, &rectClip);
	CHECK_BLIT_SURFACE(pTarget);
	::SDL_BlitSurface(src, &rectSrc, dest, &rectDest);
	::SDL_SetClipRect(dest, nullptr);
	pTarget->mySDLTempRelockSurface();
#endif
}
void SimpleImage::renderImageApplyingMapping(BaseEngine* pEngine, DrawingSurface* pTarget,
	int iXDrawLocation, int iYDrawLocation, int iWidth, int iHeight,
	ImagePixelMapping* mapping) const
{
	if (mapping == nullptr)
		mapping = &nullMapping;
	int xStart = iXDrawLocation;
	int yStart = iYDrawLocation;
	int xMinOffset = 0;
	int xMaxOffset = iWidth;
	int yMinOffset = 0;
	int yMaxOffset = iHeight;
	int iLHS = pEngine->convertClickedToVirtualPixelXPosition(0);
	int iTop = pEngine->convertClickedToVirtualPixelYPosition(0);
	int iRHS = pEngine->convertClickedToVirtualPixelXPosition(pEngine->getWindowWidth());
	int iBottom = pEngine->convertClickedToVirtualPixelYPosition(pEngine->getWindowHeight());
	if (!pEngine->getRedrawAllScreen())
	{
		if ((xStart + iWidth < pEngine->getRedrawRectVirtualLeft())
			|| (xStart > pEngine->getRedrawRectVirtualRight())
			|| (yStart + iHeight < pEngine->getRedrawRectVirtualTop())
			|| (yStart > pEngine->getRedrawRectVirtualBottom()))
		{
			return;
		}
	}
	else
	{
		if ((xStart > iRHS)
			|| (xStart + iWidth < iLHS)
			|| (yStart > iBottom)
			|| (yStart + iHeight < iTop))
		{
			return;
		}
	}
	if (xStart + xMinOffset < iLHS)
		xMinOffset = iLHS - xStart;
    if (yStart + yMinOffset < iTop)
		yMinOffset = iTop - yStart;
	if (xStart + xMaxOffset > iRHS)
		xMaxOffset = iRHS - xStart;
	if (yStart + yMaxOffset > iBottom)
		yMaxOffset = iBottom - yStart;
	if (!pEngine->getRedrawAllScreen())
	{
		int iRedrawPos = pEngine->getRedrawRectVirtualLeft();
		if (iRedrawPos > xStart + xMinOffset)
			xMinOffset = iRedrawPos - xStart;
		iRedrawPos = pEngine->getRedrawRectVirtualTop();
		if (iRedrawPos > yStart + yMinOffset)
			yMinOffset = iRedrawPos - yStart;
		iRedrawPos = pEngine->getRedrawRectVirtualRight();
		if (iRedrawPos < xStart + xMaxOffset)
			xMaxOffset = iRedrawPos - xStart;
		iRedrawPos = pEngine->getRedrawRectVirtualBottom();
		if (iRedrawPos < yStart + yMaxOffset)
			yMaxOffset = iRedrawPos - yStart;
	}
	if (xMaxOffset <= xMinOffset)
	{
		return;
	}
	if (yMaxOffset <= yMinOffset)
		return;
	double dx, dy;
	int iPixel;
	for (int iYOffset = yMinOffset; iYOffset < yMaxOffset; ++iYOffset)
	{
		for (int iXOffset = xMinOffset; iXOffset < xMaxOffset; ++iXOffset)
		{
			dx = iXOffset;
			dy = iYOffset;
			if (mapping->mapCoordinates(dx, dy, *this))
			{ 
				int iColour = 0xffffff & theData->getRawPixelColour((int)(dx + 0.5), (int)(dy + 0.5));
				if (mapping->changePixelColour(iXDrawLocation + iXOffset, iYDrawLocation + iYOffset, iColour, pTarget))
				{ 
					pTarget->setPixel(iXDrawLocation + iXOffset, iYDrawLocation + iYOffset, iColour );
				}
			}
		}
	}
}
