#include "header.h"
#if defined(_MSC_VER)
#include <SDL_syswm.h>
#endif
#include <math.h>
#include "BaseEngine.h"
#include "DisplayableObject.h"
#include "DrawingSurface.h"
#include "FontManager.h"
#include <utility>
const double DrawingSurface::MY_PI = 3.14159265358979323846;
DrawingSurface::DrawingSurface(BaseEngine* m_pCreatorEngine)
	: m_pSDLSurface(nullptr), m_pCreatorEngine(m_pCreatorEngine), mySDLSurfaceLockedCount(0), m_pFilter(nullptr),
	checkBoundsForDrawings(false), m_iBoundsTop(0), m_iBoundsBottom(0), m_iBoundsLeft(0), m_iBoundsRight(0),
	m_bTempUnlocked(false)
{
	this->setDrawPointsFilter(m_pCreatorEngine);
}
double DrawingSurface::getAngle(double tX1, double tY1, double tX2, double tY2)
{
	double dAngle = MY_PI / 2; 
	if (tX1 != tX2)
		dAngle = atan((double)(tY2 - tY1) / (double)(tX2 - tX1));
	else if (tY2 < tY1)
		dAngle += MY_PI;
	if (tX2 < tX1)
		dAngle += MY_PI;
	return dAngle;
}
void DrawingSurface::drawFastString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont)
{
	if (pFont == NULL)
		pFont = m_pCreatorEngine->getDefaultFont();
	SDL_Color color = { (Uint8)((uiColour & 0xff0000) >> 16), (Uint8)((uiColour & 0xff00) >> 8), (Uint8)((uiColour & 0xff)), 0 };
	if ((pFont != NULL) && (pFont->getTTFFont() != NULL))
	{
		SDL_Surface *sText = TTF_RenderText_Solid(pFont->getTTFFont(), pText, color);
		SDL_Rect rcDest = { iX,iY,0,0 };
		mySDLTempUnlockSurface();
		SDL_BlitSurface(sText, NULL, m_pSDLSurface, &rcDest);
		mySDLTempRelockSurface();
		SDL_FreeSurface(sText);
	}
}
void DrawingSurface::drawScalableString(int iX, int iY, const char* pText, unsigned int uiColour, Font* pFont)
{
	if (pFont == NULL)
		pFont = m_pCreatorEngine->getDefaultFont();
	SDL_Color color = { (Uint8)((uiColour & 0xff0000) >> 16), (Uint8)((uiColour & 0xff00) >> 8), (Uint8)((uiColour & 0xff)), 0 };
	unsigned int testColor = 0;
	if ((pFont != NULL) && (pFont->getTTFFont() != NULL))
	{
		SDL_Surface *sText = TTF_RenderText_Solid(pFont->getTTFFont(), pText, color);
		SDL_Rect rcDest = { iX,iY,0,0 };
		for (int x = 0; x < sText->w; x++)
		{
			for (int y = 0; y < sText->h; y++)
			{
				switch (sText->format->BitsPerPixel)
				{
				case 8:
					testColor = *((Uint8*)sText->pixels + y * sText->pitch + x);
					break;
				case 16:
					testColor = *((Uint16*)sText->pixels + y * sText->pitch / 2 + x);
					break;
				case 32:
					testColor = *((Uint32*)sText->pixels + y * sText->pitch / 4 + x);
					break;
				default: 
					testColor = 0;
					break;
				}				
				if ( testColor )
					setPixel(x + iX, y + iY, uiColour);
			}
		}
		SDL_FreeSurface(sText);
	}
}
void DrawingSurface::copyEntireSurface( DrawingSurface* pFrom )
{
	memcpy(m_pSDLSurface->pixels, pFrom->m_pSDLSurface->pixels, sizeof(unsigned int) * getIntsPerWindowRow() * getSurfaceHeight());
}
void DrawingSurface::copyRectangleFrom(DrawingSurface* pFrom, int iRealX, int iRealY, int iWidth, int iHeight, int iSourceOffsetX, int iSourceOffsetY)
{
	if (iRealX + iWidth < 0)
		return; 
	if (iRealY + iHeight < 0)
		return; 
	if (iRealX >= pFrom->getSurfaceWidth() )
		return; 
	if (iRealY >= pFrom->getSurfaceHeight() )
		return; 
	if (iRealX < 0) { iWidth += iRealX;  iRealX = 0;  }
	if (iRealY < 0) { iHeight += iRealY; iRealY = 0;  }
	if (iRealX + iSourceOffsetX < 0) { iWidth += (iRealX + iSourceOffsetX);  iRealX = -iSourceOffsetX;  }
	if (iRealY + iSourceOffsetY < 0) { iHeight += (iRealY + iSourceOffsetY); iRealY = -iSourceOffsetY;  }
	if ((iRealX + iWidth) >= pFrom->getSurfaceWidth())
		iWidth = pFrom->getSurfaceWidth() - iRealX;
	if ((iRealY + iHeight) >= pFrom->getSurfaceHeight())
		iHeight = pFrom->getSurfaceHeight() - iRealY;
	if (iRealX + iSourceOffsetX + iWidth >= pFrom->getSurfaceWidth() )    iWidth  = pFrom->getSurfaceWidth()  - iRealX - iSourceOffsetX;
	if (iRealY + iSourceOffsetY + iHeight >= pFrom->getSurfaceHeight() )  iHeight = pFrom->getSurfaceHeight() - iRealY - iSourceOffsetY;
	int iStartDest = iRealY * getIntsPerWindowRow() + iRealX;
	int iStartSrc = (iRealY + iSourceOffsetY) * getIntsPerWindowRow() + iRealX + iSourceOffsetX;
	int iIncrement = getIntsPerWindowRow() - iWidth;
#if AVOID_BLIT
	unsigned int * puiSource = ((unsigned int *)pFrom->m_pSDLSurface->pixels) + iStartSrc;
	unsigned int * puiDest = ((unsigned int *)m_pSDLSurface->pixels) + iStartDest;
	for (int i = 0; i < iHeight; i++)
	{
		for (int j = 0; j < iWidth; j++)
			*puiDest++ = *puiSource++;
		puiSource += iIncrement;
		puiDest += iIncrement;
	}
#else
	SDL_Rect rectDest = { iRealX, iRealY, iWidth, iHeight };
	SDL_Rect rectSrc = { iRealX + iSourceOffsetX, iRealY + iSourceOffsetY, iWidth, iHeight };
	mySDLTempUnlockSurface();
	CHECK_BLIT_SURFACE(this);
	::SDL_BlitSurface(pFrom->m_pSDLSurface, &rectSrc, m_pSDLSurface, &rectDest);
	mySDLTempRelockSurface();
#endif
}
void DrawingSurface::drawVerticalSidedRegion(
	double fX1, double fX2,
	double fY1a, double fY2a, 
	double fY1b, double fY2b, 
	unsigned int uiColour)
{
	if ( checkBoundsForDrawings )
	{
		if (fX1 < m_iBoundsLeft && fX2 < m_iBoundsLeft)
			return; 
		if (fX1 > m_iBoundsRight && fX2 > m_iBoundsRight)
			return; 
		if (fY1a < m_iBoundsTop && fY1b < m_iBoundsTop && fY2a < m_iBoundsTop && fY2b < m_iBoundsTop)
			return; 
		if (fY1a > m_iBoundsBottom && fY1b > m_iBoundsBottom && fY2a > m_iBoundsBottom && fY2b > m_iBoundsBottom)
			return; 
	}
	if (fX2<  fX1) { std::swap(fX1, fX2); std::swap(fY1a, fY2a); std::swap(fY1b, fY2b); }
	int iXStart = (int)(fX1 + 0.5);
	int iXEnd = (int)(fX2 + 0.5);
	if (iXStart == iXEnd)
	{
		int iYStart = (int)(fY1a + 0.5);
		int iYEnd = (int)(fY2a + 0.5);
		for (int iY = iYStart; iY <= iYEnd; iY++)
			setPixel(iXStart, iY, uiColour);
	}
	else
	{
		int iYStart = (int)(fY1a + 0.5);
		int iYEnd = (int)(fY1b + 0.5);
		if (iYStart > iYEnd) std::swap(iYStart, iYEnd);
		for (int iY = iYStart; iY <= iYEnd; iY++)
			setPixel(iXStart, iY, uiColour);
		for (int iX = iXStart + 1; iX< iXEnd; iX++)
		{
			double fYStart = fY1a + ((((double)iX) - fX1)*(fY2a - fY1a)) / (fX2 - fX1);
			double fYEnd = fY1b + ((((double)iX) - fX1)*(fY2b - fY1b)) / (fX2 - fX1);
			if (fYEnd<  fYStart) std::swap(fYStart, fYEnd);
			int iYStart2 = (int)(fYStart + 0.5);
			int iYEnd2 = (int)(fYEnd + 0.5);
			for (int iY = iYStart2; iY <= iYEnd2; iY++)
				setPixel(iX, iY, uiColour);
		}
		iYStart = (int)(fY2a + 0.5);
		iYEnd = (int)(fY2b + 0.5);
		if (iYStart>  iYEnd) std::swap(iYStart, iYEnd);
		for (int iY = iYStart; iY <= iYEnd; iY++)
			setPixel(iXEnd, iY, uiColour);
	}
}
void DrawingSurface::drawTriangle(
	double fX1, double fY1,
	double fX2, double fY2,
	double fX3, double fY3,
	unsigned int uiColour)
{
	if (checkBoundsForDrawings)
	{
		if (fX1 < m_iBoundsLeft && fX2 < m_iBoundsLeft && fX3 < m_iBoundsLeft)
			return; 
		if (fX1 >= m_iBoundsRight && fX2 >= m_iBoundsRight && fX3 >= m_iBoundsRight)
			return; 
		if (fY1 < m_iBoundsTop && fY2 < m_iBoundsTop && fY3 < m_iBoundsTop)
			return; 
		if (fY1 >= m_iBoundsBottom && fY2 >= m_iBoundsBottom && fY3 >= m_iBoundsBottom )
			return; 
	}
	if (fX1 > fX2) { std::swap(fX1, fX2); std::swap(fY1, fY2); } 
	if (fX2 > fX3) { std::swap(fX2, fX3); std::swap(fY2, fY3); } 
	if (fX1 > fX2) { std::swap(fX1, fX2); std::swap(fY1, fY2); } 
	if (fX1 == fX2)
		drawVerticalSidedRegion(fX1, fX3, fY1, fY3, fY2, fY3, uiColour);
	else if (fX2 == fX3)
		drawVerticalSidedRegion(fX1, fX3, fY1, fY2, fY1, fY3, uiColour);
	else
	{
		double dSplitPointY = (double)fY1 +
			(((double)((fX2 - fX1)*(fY3 - fY1)))
				/ (double)(fX3 - fX1));
		drawVerticalSidedRegion(fX1, fX2, fY1, fY2, fY1, dSplitPointY, uiColour);
		drawVerticalSidedRegion(fX2, fX3, fY2, fY3, dSplitPointY, fY3, uiColour);
	}
}
void DrawingSurface::drawRectangle(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour)
{
	if (checkBoundsForDrawings)
	{
		if (iX1 < m_iBoundsLeft && iX2 < m_iBoundsLeft)
			return; 
		if (iX1 >= m_iBoundsRight && iX2 >= m_iBoundsRight)
			return; 
		if (iY1 < m_iBoundsTop && iY2 < m_iBoundsTop)
			return; 
		if (iY1 >= m_iBoundsBottom && iY2 >= m_iBoundsBottom)
			return; 
	}
	if (iX2 < iX1) { int t = iX1; iX1 = iX2; iX2 = t; }
	if (iY2 < iY1) { int t = iY1; iY1 = iY2; iY2 = t; }
	for (int iX = iX1; iX <= iX2; iX++)
		for (int iY = iY1; iY <= iY2; iY++)
			setPixel(iX, iY, uiColour);
}
void DrawingSurface::drawOval(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour)
{
	if (checkBoundsForDrawings)
	{
		if (iX1 < m_iBoundsLeft && iX2 < m_iBoundsLeft )
			return; 
		if (iX1 >= m_iBoundsRight && iX2 >= m_iBoundsRight )
			return; 
		if (iY1 < m_iBoundsTop && iY2 < m_iBoundsTop )
			return; 
		if (iY1 >= m_iBoundsBottom && iY2 >= m_iBoundsBottom )
			return; 
	}
	if (iX2 < iX1) { int t = iX1; iX1 = iX2; iX2 = t; }
	if (iY2 < iY1) { int t = iY1; iY1 = iY2; iY2 = t; }
	double fCentreX = ((double)(iX2 + iX1)) / 2.0;
	double fCentreY = ((double)(iY2 + iY1)) / 2.0;
	double fXFactor = (double)((iX2 - iX1) * (iX2 - iX1)) / 4.0;
	double fYFactor = (double)((iY2 - iY1) * (iY2 - iY1)) / 4.0;
	double fDist;
	for (int iX = iX1; iX <= iX2; iX++)
		for (int iY = iY1; iY <= iY2; iY++)
		{
			fDist = ((double)iX - fCentreX) * ((double)iX - fCentreX) / fXFactor
				+ ((double)iY - fCentreY) * ((double)iY - fCentreY) / fYFactor;
			if (fDist <= 1.0)
				setPixel(iX, iY, uiColour);
		}
}
void DrawingSurface::drawHollowOval(int iX1, int iY1, int iX2, int iY2, int iX3, int iY3, int iX4, int iY4, unsigned int uiColour)
{
	if (checkBoundsForDrawings)
	{
		if (iX1 < m_iBoundsLeft && iX2 < m_iBoundsLeft && iX3 < m_iBoundsLeft && iX4 < m_iBoundsLeft)
			return; 
		if (iX1 >= m_iBoundsRight && iX2 >= m_iBoundsRight && iX3 >= m_iBoundsRight && iX4 >= m_iBoundsRight)
			return; 
		if (iY1 < m_iBoundsTop && iY2 < m_iBoundsTop && iY3 < m_iBoundsTop && iY4 < m_iBoundsTop)
			return; 
		if (iY1 >= m_iBoundsBottom && iY2 >= m_iBoundsBottom && iY3 >= m_iBoundsBottom && iY4 >= m_iBoundsBottom)
			return; 
	}
	if (iX2 < iX1) std::swap(iX1, iX2);
	if (iY2 < iY1) std::swap(iY1, iY2);
	if (iX4 < iX3) std::swap(iX3, iX4);
	if (iY4 < iY3) std::swap(iY3, iY4);
	double fCentreX1 = ((double)(iX2 + iX1)) / 2.0;
	double fCentreY1 = ((double)(iY2 + iY1)) / 2.0;
	double fXFactor1 = (double)((iX2 - iX1) * (iX2 - iX1)) / 4.0;
	double fYFactor1 = (double)((iY2 - iY1) * (iY2 - iY1)) / 4.0;
	double fCentreX2 = ((double)(iX4 + iX3)) / 2.0;
	double fCentreY2 = ((double)(iY4 + iY3)) / 2.0;
	double fXFactor2 = (double)((iX4 - iX3) * (iX4 - iX3)) / 4.0;
	double fYFactor2 = (double)((iY4 - iY3) * (iY4 - iY3)) / 4.0;
	double fDist1, fDist2;
	for (int iX = iX1; iX <= iX2; iX++)
		for (int iY = iY1; iY <= iY2; iY++)
		{
			fDist1 = ((double)iX - fCentreX1) * ((double)iX - fCentreX1) / fXFactor1
				+ ((double)iY - fCentreY1) * ((double)iY - fCentreY1) / fYFactor1;
			fDist2 = ((double)iX - fCentreX2) * ((double)iX - fCentreX2) / fXFactor2
				+ ((double)iY - fCentreY2) * ((double)iY - fCentreY2) / fYFactor2;
			if ((fDist1 <= 1.0) && (fDist2 >= 1.0))
				setPixel(iX, iY, uiColour);
		}
}
void DrawingSurface::drawLine(double fX1, double fY1, double fX2, double fY2,
	unsigned int uiColour)
{
	if (checkBoundsForDrawings)
	{
		if (fX1 < m_iBoundsLeft && fX2 < m_iBoundsLeft )
			return; 
		if (fX1 >= m_iBoundsRight && fX2 >= m_iBoundsRight )
			return; 
		if (fY1 < m_iBoundsTop && fY2 < m_iBoundsTop )
			return; 
		if (fY1 >= m_iBoundsBottom && fY2 >= m_iBoundsBottom )
			return; 
	}
	int iX1 = (int)(fX1 + 0.5);
	int iX2 = (int)(fX2 + 0.5);
	int iY1 = (int)(fY1 + 0.5);
	int iY2 = (int)(fY2 + 0.5);
	int iSteps = (iX2 - iX1);
	if (iSteps < 0) iSteps = -iSteps;
	if (iY2 > iY1) iSteps += (iY2 - iY1); else iSteps += (iY1 - iY2);
	iSteps += 2;
	double fXStep = ((double)(fX2 - fX1)) / iSteps;
	double fYStep = ((double)(fY2 - fY1)) / iSteps;
	for (int i = 0; i <= iSteps; i++)
	{
		setPixel((int)(0.5 + fX1 + fXStep * i), (int)(0.5 + fY1 + fYStep * i), uiColour);
	}
}
void DrawingSurface::drawThickLine(double fX1, double fY1, double fX2, double fY2,
	unsigned int uiColour, int iThickness)
{
	if (checkBoundsForDrawings)
	{
		if (fX1 < m_iBoundsLeft && fX2 < m_iBoundsLeft )
			return; 
		if (fX1 >= m_iBoundsRight && fX2 >= m_iBoundsRight )
			return; 
		if (fY1 < m_iBoundsTop && fY2 < m_iBoundsTop )
			return; 
		if (fY1 >= m_iBoundsBottom && fY2 >= m_iBoundsBottom )
			return; 
	}
	if (iThickness < 2)
	{ 
		drawLine(fX1, fY1, fX2, fY2, uiColour);
		return;
	}
	double fAngle1 = getAngle(fX1, fY1, fX2, fY2);
	double fAngle1a = fAngle1 - ((5 * M_PI) / 4.0);
	double fAngle1b = fAngle1 + ((5 * M_PI) / 4.0);
	double fRectX1 = fX1 + iThickness * cos(fAngle1a) * 0.5;
	double fRectY1 = fY1 + iThickness * sin(fAngle1a) * 0.5;
	double fRectX2 = fX1 + iThickness * cos(fAngle1b) * 0.5;
	double fRectY2 = fY1 + iThickness * sin(fAngle1b) * 0.5;
	double fAngle2 = fAngle1 + M_PI;
	double fAngle2a = fAngle2 - ((5 * M_PI) / 4.0);
	double fAngle2b = fAngle2 + ((5 * M_PI) / 4.0);
	double fRectX3 = fX2 + iThickness * cos(fAngle2a) * 0.5;
	double fRectY3 = fY2 + iThickness * sin(fAngle2a) * 0.5;
	double fRectX4 = fX2 + iThickness * cos(fAngle2b) * 0.5;
	double fRectY4 = fY2 + iThickness * sin(fAngle2b) * 0.5;
	drawTriangle(fRectX1, fRectY1, fRectX2, fRectY2, fRectX3, fRectY3, uiColour);
	drawTriangle(fRectX3, fRectY3, fRectX4, fRectY4, fRectX1, fRectY1, uiColour);
}
void DrawingSurface::drawPolygon(
	int iPoints, double* pXArray, double* pYArray,
	unsigned int uiColour)
{
	if (iPoints == 1)
	{
		setPixel( (int)(pXArray[0]+0.5), (int)(pYArray[0] + 0.5), uiColour);
		return;
	}
	if (iPoints == 2)
	{
		drawLine(pXArray[0], pYArray[0], pXArray[1], pYArray[1], uiColour);
		return;
	}
	double fXCentre, fYCentre; 
	int i2, i3;
	double fAngle1, fAngle2, fAngle3;
	for (int i1 = 0; i1 < iPoints; i1++)
	{
		i2 = i1 + 1; if (i2 >= iPoints) i2 -= iPoints;
		i3 = i1 + 2; if (i3 >= iPoints) i3 -= iPoints;
		fXCentre = (pXArray[i1] + pXArray[i2] + pXArray[i3]) / 3.0;
		fYCentre = (pYArray[i1] + pYArray[i2] + pYArray[i3]) / 3.0;
		fAngle1 = getAngle(fXCentre, fYCentre, pXArray[i1], pYArray[i1]);
		fAngle2 = getAngle(fXCentre, fYCentre, pXArray[i2], pYArray[i2]);
		fAngle3 = getAngle(fXCentre, fYCentre, pXArray[i3], pYArray[i3]);
		fAngle2 -= fAngle1; if (fAngle2 < 0) fAngle2 += 2 * M_PI;
		fAngle3 -= fAngle1; if (fAngle3 < 0) fAngle3 += 2 * M_PI;
		if (fAngle2 < fAngle3)
		{ 
			bool bPointIsWithinTriangle = false;
			if (iPoints > 3)
			{ 
				double fLineAngle12 = getAngle(pXArray[i1], pYArray[i1], pXArray[i2], pYArray[i2]);
				if (fLineAngle12 < 0)
					fLineAngle12 += M_PI * 2.0;
				double fLineAngle23 = getAngle(pXArray[i2], pYArray[i2], pXArray[i3], pYArray[i3]);
				if (fLineAngle23 < 0)
					fLineAngle23 += M_PI * 2.0;
				double fLineAngle31 = getAngle(pXArray[i3], pYArray[i3], pXArray[i1], pYArray[i1]);
				if (fLineAngle31 < 0)
					fLineAngle31 += M_PI * 2.0;
				for (int i = i3 + 1; i != i1; i++)
				{
					if (i >= iPoints)
					{
						i = 0;
						if (i1 == 0)
							break; 
					}
					double fPointAngle1 = getAngle(pXArray[i1], pYArray[i1], pXArray[i], pYArray[i]);
					if (fPointAngle1 < 0)
						fPointAngle1 += M_PI * 2.0;
					fPointAngle1 -= fLineAngle12;
					if (fPointAngle1 < 0)
						fPointAngle1 += M_PI * 2.0;
					double fPointAngle2 = getAngle(pXArray[i2], pYArray[i2], pXArray[i], pYArray[i]);
					if (fPointAngle2 < 0)
						fPointAngle2 += M_PI * 2.0;
					fPointAngle2 -= fLineAngle23;
					if (fPointAngle2 < 0)
						fPointAngle2 += M_PI * 2.0;
					double fPointAngle3 = getAngle(pXArray[i3], pYArray[i3], pXArray[i], pYArray[i]);
					if (fPointAngle3 < 0)
						fPointAngle3 += M_PI * 2.0;
					fPointAngle3 -= fLineAngle31;
					if (fPointAngle3 < 0)
						fPointAngle3 += M_PI * 2.0;
					if ((fPointAngle1 < M_PI) && (fPointAngle2 < M_PI) && (fPointAngle3 < M_PI))
						bPointIsWithinTriangle = true;
				}
			}
			if (!bPointIsWithinTriangle)
			{
				drawTriangle(pXArray[i1], pYArray[i1], pXArray[i2], pYArray[i2],
					pXArray[i3], pYArray[i3], uiColour);
				for (int i = i2; i < (iPoints - 1); i++)
				{
					pXArray[i] = pXArray[i + 1];
					pYArray[i] = pYArray[i + 1];
				}
				if (iPoints > 3)
					drawPolygon(iPoints - 1, pXArray, pYArray, uiColour);
				return; 
			}
		}
	}
}
void DrawingSurface::drawShortenedArrow(int iX1, int iY1, int iX2, int iY2,
	int iShortenedStart, int iShortenedEnd,
	unsigned int uiColour, int iThickness,
	int iHeadSize)
{
	if (checkBoundsForDrawings)
	{
		if (iX1 < m_iBoundsLeft && iX2 < m_iBoundsLeft)
			return; 
		if (iX1 >= m_iBoundsRight && iX2 >= m_iBoundsRight)
			return; 
		if (iY1 < m_iBoundsTop && iY2 < m_iBoundsTop)
			return; 
		if (iY1 >= m_iBoundsBottom && iY2 >= m_iBoundsBottom)
			return; 
	}
	double dAngle1 = getAngle(iX1, iY1, iX2, iY2);
	double dAngle2 = dAngle1 + M_PI;
	double dX1 = iX1 + iShortenedStart * cos(dAngle1);
	double dY1 = iY1 + iShortenedStart * sin(dAngle1);
	double dX2 = iX2 + iShortenedEnd * cos(dAngle2);
	double dY2 = iY2 + iShortenedEnd * sin(dAngle2);
	if (iThickness < 2)
	{ 
		drawLine(dX1, dY1, dX2, dY2, uiColour);
	}
	else
	{
		double dX1l = iX1 + iShortenedStart * cos(dAngle1);
		double dY1l = iY1 + iShortenedStart * sin(dAngle1);
		double dX2l = iX2 + (iShortenedEnd + iThickness * 1.5) * cos(dAngle2);
		double dY2l = iY2 + (iShortenedEnd + iThickness * 1.5) * sin(dAngle2);
		drawThickLine(dX1l, dY1l, dX2l, dY2l, uiColour, iThickness);
	}
	drawTriangle(
		dX2, dY2,
		dX2 + iHeadSize * cos(dAngle2 + M_PI / 6.0), dY2 + iHeadSize * sin(dAngle2 + M_PI / 6.0),
		dX2 + iHeadSize * cos(dAngle2 - M_PI / 6.0), dY2 + iHeadSize * sin(dAngle2 - M_PI / 6.0),
		uiColour);
}
void DrawingSurface::drawShortenedLine(int iX1, int iY1, int iX2, int iY2, int iShortenedStart, int iShortenedEnd, unsigned int uiColour, int iThickness)
{
	if (checkBoundsForDrawings)
	{
		if (iX1 < m_iBoundsLeft && iX2 < m_iBoundsLeft )
			return; 
		if (iX1 >= m_iBoundsRight && iX2 >= m_iBoundsRight )
			return; 
		if (iY1 < m_iBoundsTop && iY2 < m_iBoundsTop )
			return; 
		if (iY1 >= m_iBoundsBottom && iY2 >= m_iBoundsBottom )
			return; 
	}
	double dAngle1 = getAngle(iX1, iY1, iX2, iY2);
	double dAngle2 = dAngle1 + M_PI;
	if (iThickness < 2)
	{ 
		double dX1 = iX1 + iShortenedStart * cos(dAngle1);
		double dY1 = iY1 + iShortenedStart * sin(dAngle1);
		double dX2 = iX2 + iShortenedEnd * cos(dAngle2);
		double dY2 = iY2 + iShortenedEnd * sin(dAngle2);
		drawLine(dX1, dY1, dX2, dY2, uiColour);
	}
	else
	{
		double dX1l = iX1 + iShortenedStart * cos(dAngle1);
		double dY1l = iY1 + iShortenedStart * sin(dAngle1);
		double dX2l = iX2 + iShortenedEnd * cos(dAngle2);
		double dY2l = iY2 + iShortenedEnd * sin(dAngle2);
		drawThickLine(dX1l, dY1l, dX2l, dY2l, uiColour, iThickness);
	}
}
int DrawingSurface::getVirtualRedrawMinX()
{
	int iMin = convertRealToVirtualXPosition(0);
	if (this->m_pCreatorEngine->getRedrawAllScreen())
		return iMin;
 	int iRedrawMin = this->m_pCreatorEngine->getRedrawRectVirtualLeft();
	if (iRedrawMin > iMin)
		iMin = iRedrawMin;
	return iMin;
}
int DrawingSurface::getVirtualRedrawMinY()
{
	int iMin = convertRealToVirtualYPosition(0);
	if (this->m_pCreatorEngine->getRedrawAllScreen())
		return iMin;
	int iRedrawMin = this->m_pCreatorEngine->getRedrawRectVirtualTop();
	if (iRedrawMin > iMin)
		iMin = iRedrawMin;
	return iMin;
}
int DrawingSurface::getVirtualRedrawMaxX()
{
	int iMax = convertRealToVirtualXPosition(getSurfaceWidth());
	if (this->m_pCreatorEngine->getRedrawAllScreen())
		return iMax;
	int iRedrawMax = this->m_pCreatorEngine->getRedrawRectVirtualRight();
	if (iMax > iRedrawMax )
		iMax = iRedrawMax;
	return iMax;
}
int DrawingSurface::getVirtualRedrawMaxY()
{
	int iMax = convertRealToVirtualYPosition(getSurfaceHeight());
	if (this->m_pCreatorEngine->getRedrawAllScreen())
		return iMax;
	int iRedrawMax = this->m_pCreatorEngine->getRedrawRectVirtualBottom();
	if (iMax > iRedrawMax )
		iMax = iRedrawMax;
	return iMax;
}
int DrawingSurface::getRealRedrawMinX()
{
	if (m_pCreatorEngine->getRedrawAllScreen())
		return 0;
	int iMin = 0;
	int iRedrawMin = this->m_pCreatorEngine->getRedrawRectRealLeft();
	if (iRedrawMin > iMin)
		iMin = iRedrawMin;
	return iMin;
}
int DrawingSurface::getRealRedrawMinY()
{
	if (m_pCreatorEngine->getRedrawAllScreen())
		return 0;
	int iMin = 0;
	int iRedrawMin = this->m_pCreatorEngine->getRedrawRectRealTop();
	if (iRedrawMin > iMin)
		iMin = iRedrawMin;
	return iMin;
}
int DrawingSurface::getRealRedrawMaxX()
{
	if (m_pCreatorEngine->getRedrawAllScreen())
		return getSurfaceWidth();
	int iMax = getSurfaceWidth();
	int iRedrawMax = this->m_pCreatorEngine->getRedrawRectRealRight();
	if (iMax > iRedrawMax )
		iMax = iRedrawMax;
	return iMax;
}
int DrawingSurface::getRealRedrawMaxY()
{
	if (m_pCreatorEngine->getRedrawAllScreen())
		return getSurfaceHeight();
	int iMax = getSurfaceHeight();
	int iRedrawMax = this->m_pCreatorEngine->getRedrawRectRealBottom();
	if (iMax > iRedrawMax )
		iMax = iRedrawMax;
	return iMax;
}
void DrawingSurface::rawDrawOval(int iX1, int iY1, int iX2, int iY2, unsigned int uiColour)
{
	if (iX2 < iX1) { int t = iX1; iX1 = iX2; iX2 = t; }
	if (iY2 < iY1) { int t = iY1; iY1 = iY2; iY2 = t; }
	double fCentreX = ((double)(iX2 + iX1)) / 2.0;
	double fCentreY = ((double)(iY2 + iY1)) / 2.0;
	double fXFactor = (double)((iX2 - iX1) * (iX2 - iX1)) / 4.0;
	double fYFactor = (double)((iY2 - iY1) * (iY2 - iY1)) / 4.0;
	double fDist;
	for (int iX = iX1; iX <= iX2; iX++)
		for (int iY = iY1; iY <= iY2; iY++)
		{
			fDist = ((double)iX - fCentreX) * ((double)iX - fCentreX) / fXFactor
				+ ((double)iY - fCentreY) * ((double)iY - fCentreY) / fYFactor;
			if (fDist <= 1.0)
				rawSetPixel(iX, iY, uiColour);
		}
}
