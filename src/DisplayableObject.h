#ifndef DISPLAYABLEOBJECT_H
#define DISPLAYABLEOBJECT_H
class BaseEngine;
class DisplayableObject
{
public:
	DisplayableObject(BaseEngine* pEngine, int iWidth = 0, int iHeight = 0, bool useTopLeftFor00 = true);
	DisplayableObject(int xStart, int yStart, BaseEngine* pEngine, int iWidth, int iHeight, bool useTopLeftFor00 = true);
	virtual ~DisplayableObject(void);
	virtual void virtDraw();
	virtual void virtDoUpdate( int iCurrentTime );
	virtual long virtNotify( int iSignalNumber, int x, int y ) { return 0; }
	void setSize(int width, int height)
	{
		m_iDrawWidth = width;
		m_iDrawHeight = height;
	}
	int getDrawWidth() const { return m_iDrawWidth;  }
	int getDrawHeight() const { return m_iDrawHeight; }
	int getDrawingRegionLeft() const { return m_iCurrentScreenX + m_iStartDrawPosX; }
	int getDrawingRegionRight() const { return m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth; }
	int getDrawingRegionTop() const { return m_iCurrentScreenY + m_iStartDrawPosY; }
	int getDrawingRegionBottom() const { return m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight; }
	virtual bool deleteOnRemoval() const { return m_bDeleteWhenContainerDeleted; }
	void setShouldDeleteOnRemoval( bool deleteMe ) { m_bDeleteWhenContainerDeleted = deleteMe; }
	BaseEngine* getEngine() const { return m_pEngine; }
	void redrawDisplay();
	void redrawRectangle();
	bool virtIsObjectInRedrawArea();
	int getXCentre() const { return m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth/2; }
	int getYCentre() const { return m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight / 2; }
	void setVisible( bool bVisible ) { m_bVisible = bVisible; }
	bool isVisible() const { return m_bVisible; }
	void fixPosition();
	virtual bool virtIsPositionWithinObject( int iX, int iY )
	{
		if (iX < (m_iCurrentScreenX + m_iStartDrawPosX)) return false;
		if (iX >= (m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth)) return false;
		if (iY < (m_iCurrentScreenY + m_iStartDrawPosY)) return false;
		if (iY >= (m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight)) return false;
		return true;
	}
	virtual void setPosition(int x, int y)
	{
		m_iCurrentScreenX = x - m_iStartDrawPosX;
		m_iCurrentScreenY = y - m_iStartDrawPosY;
	}
	bool getHasActed() const { return m_bHasActed; }
	void setHasActed(bool hasActed) { m_bHasActed = hasActed; }
	int getDefaultColour() const { return m_iColour; }
	void setDefaultColour(int iColour) { m_iColour = iColour; }
	virtual void virtKeyUp(int iKeyCode) {}
	virtual void virtKeyDown(int iKeyCode) {}
	virtual void virtMouseMoved(int iX, int iY) {}
	virtual void virtMouseDown(int iButton, int iX, int iY) {}
	virtual void virtMouseUp(int iButton, int iX, int iY) {}
	virtual bool virtSingleItemMouseDown(int iButton, int iX, int iY) { return false; }
protected:
	BaseEngine* m_pEngine;
	int m_iCurrentScreenX;
	int m_iCurrentScreenY;
	int m_iStartDrawPosX;
	int m_iStartDrawPosY;
	int m_iDrawWidth;
	int m_iDrawHeight;
	int m_iColour;
	bool m_bVisible;
	bool m_bHasActed;
	bool m_bDeleteWhenContainerDeleted;
};
#endif
