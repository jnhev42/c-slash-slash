#pragma once
#include "BaseEngine.h"
class TileManager
{
public:
	TileManager( int iTileHeight, int iTileWidth )
		: m_pData(NULL)
		, m_iMapWidth(0)
		, m_iMapHeight(0)
		, m_iBaseScreenX(0)
		, m_iBaseScreenY(0)
		, m_iTileHeight( iTileHeight )
		, m_iTileWidth( iTileWidth )
	{
	}
	TileManager(int iTileHeight, int iTileWidth, int iMapWidth, int iMapHeight )
		: m_pData(NULL)
		, m_iMapWidth(0)
		, m_iMapHeight(0)
		, m_iBaseScreenX(0)
		, m_iBaseScreenY(0)
		, m_iTileHeight(iTileHeight)
		, m_iTileWidth(iTileWidth)
	{
		setMapSize(iMapWidth, iMapHeight);
	}
	virtual ~TileManager(void)
	{
		if ( m_pData != NULL )
			delete [] m_pData;
		m_pData = NULL;
	}
	void setMapSize(int iMapWidth, int iMapHeight)
	{
		if ( m_pData != NULL )
			delete [] m_pData;
		m_pData = new int[iMapWidth*iMapHeight];
		m_iMapWidth = iMapWidth;
		m_iMapHeight = iMapHeight;
		memset( m_pData, 0, sizeof(int)*iMapWidth*iMapHeight );
	}
	int getMapValue(int iMapX, int iMapY) const
	{
		return m_pData[ iMapX + iMapY * m_iMapWidth ];
	}
	int setMapValue(int iMapX, int iMapY, int iValue)
	{
		m_pData[ iMapX + iMapY * m_iMapWidth ] = iValue;
		return iValue;
	}
	void setAndRedrawMapValueAt(int iMapX, int iMapY, int iValue, BaseEngine* pEngine, DrawingSurface* pSurface)
	{
		setMapValue(iMapX, iMapY, iValue);
		pSurface->mySDLLockSurface(); 
		virtDrawTileAt(pEngine, pSurface, iMapX, iMapY, 
			m_iBaseScreenX + getTileWidth()*iMapX,
			m_iBaseScreenY + getTileHeight()*iMapY );
		pSurface->mySDLUnlockSurface(); 
	}
	void setTopLeftPositionOnScreen( int iScreenX, int iScreenY )
	{
		m_iBaseScreenX = iScreenX;
		m_iBaseScreenY = iScreenY;
	}
	int getMapXForScreenX( int iScreenX ) const
	{
		return (iScreenX - m_iBaseScreenX)/getTileWidth();
	}
	int getMapYForScreenY( int iScreenY ) const
	{
		return (iScreenY - m_iBaseScreenY)/getTileHeight();
	}
	bool isValidTilePosition( int iScreenX, int iScreenY ) const
	{
		if ( iScreenX < m_iBaseScreenX )
			return false;
		if ( iScreenY < m_iBaseScreenY )
			return false;
		if ( iScreenX >= ( m_iBaseScreenX + getTileWidth() * m_iMapWidth ) )
			return false;
		if ( iScreenY >= ( m_iBaseScreenY + getTileHeight() * m_iMapHeight ) )
			return false;
		return true;
	}
	int getMapWidth() const { return m_iMapWidth; }
	int getMapHeight() const { return m_iMapHeight; }
	int getTileWidth() const
	{
		return m_iTileWidth;
	}
	int getTileHeight() const
	{
		return m_iTileHeight;
	}
	void drawAllTiles(BaseEngine* pEngine, DrawingSurface* pSurface) const;
	void drawSomeTiles(BaseEngine* pEngine, DrawingSurface* pSurface, int iMapXStart, int iMapYStart, int iWidth, int iHeight) const;
	void drawToSurface(BaseEngine* pEngine, DrawingSurface* pSurface, int iMapX, int iMapY)
	{
		pSurface->mySDLLockSurface(); 
		virtDrawTileAt(pEngine, pSurface, iMapX, iMapY, m_iBaseScreenX + getTileWidth()*iMapX, m_iBaseScreenY + getTileHeight()*iMapY);
		pSurface->mySDLUnlockSurface(); 
	}
	virtual void virtDrawTileAt(
		BaseEngine* pEngine,
		DrawingSurface* pSurface,
		int iMapX, int iMapY,
		int iStartPositionScreenX, int iStartPositionScreenY ) const;
protected:
	int* m_pData;
	int m_iMapWidth;
	int m_iMapHeight;
	int m_iBaseScreenX;
	int m_iBaseScreenY;
	int m_iTileHeight;
	int m_iTileWidth;
};
