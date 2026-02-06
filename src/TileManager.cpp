#include "header.h"
#include "BaseEngine.h"
#include "TileManager.h"
void TileManager::drawAllTiles(BaseEngine* pEngine, DrawingSurface* pSurface) const
{
	pSurface->mySDLLockSurface();
	for (int iTX = 0; iTX < m_iMapWidth; iTX++)
		for (int iTY = 0; iTY < m_iMapHeight; iTY++)
		{
			virtDrawTileAt(pEngine, pSurface,
				iTX, iTY,
				m_iBaseScreenX + getTileWidth()*iTX,
				m_iBaseScreenY + getTileHeight()*iTY );
		}
	pSurface->mySDLUnlockSurface();
}
void TileManager::drawSomeTiles(BaseEngine* pEngine, DrawingSurface* pSurface, int iMapXStart, int iMapYStart, int iWidth, int iHeight ) const
{
	pSurface->mySDLLockSurface();
	for (int iTX = 0; iTX < iWidth; iTX++)
		for (int iTY = 0; iTY < iHeight; iTY++)
		{
			virtDrawTileAt(pEngine, pSurface,
				iTX + iMapXStart, iTY + iMapYStart,
				m_iBaseScreenX + getTileWidth()*iTX,
				m_iBaseScreenY + getTileHeight()*iTY);
		}
	pSurface->mySDLUnlockSurface();
}
void TileManager::virtDrawTileAt(
	BaseEngine* pEngine, 
	DrawingSurface* pSurface,
	int iMapX, int iMapY,
	int iStartPositionScreenX, int iStartPositionScreenY) const
{
	int iMapValue = getMapValue(iMapX, iMapY);
	unsigned int iColour = 0x101010 * ((iMapX + iMapY + iMapValue ) % 16);
	pSurface->drawRectangle(
		iStartPositionScreenX,	
		iStartPositionScreenY,	
		iStartPositionScreenX + getTileWidth() - 1,		
		iStartPositionScreenY + getTileHeight() - 1,	
		iColour);	
}
