#include "header.h"
#include "BaseEngine.h"
#include "DisplayableObject.h"
DisplayableObject::DisplayableObject(BaseEngine* pEngine, int iWidth, int iHeight, bool useTopLeftFor00 ) 
	:
	m_iCurrentScreenX(0),
	m_iCurrentScreenY(0),
	m_iStartDrawPosX( useTopLeftFor00 ? 0 : -iWidth/2 ),
	m_iStartDrawPosY( useTopLeftFor00 ? 0 : -iHeight / 2 ),
	m_iDrawWidth(iWidth),
	m_iDrawHeight(iHeight),
	m_pEngine(pEngine),
	m_iColour(0xff00ff),
	m_bVisible(true),
	m_bDeleteWhenContainerDeleted(true)
{
	fixPosition(); 
}
DisplayableObject::DisplayableObject(int xStart, int yStart, BaseEngine* pEngine, int iWidth, int iHeight, bool useTopLeftFor00)
	:
	m_iCurrentScreenX(xStart),
	m_iCurrentScreenY(yStart),
	m_iStartDrawPosX(useTopLeftFor00 ? 0 : -iWidth / 2),
	m_iStartDrawPosY(useTopLeftFor00 ? 0 : -iHeight / 2),
	m_iDrawWidth(iWidth),
	m_iDrawHeight(iHeight),
	m_pEngine(pEngine),
	m_iColour(0xff00ff),
	m_bVisible(true),
	m_bDeleteWhenContainerDeleted(true)
{
	fixPosition(); 
}
DisplayableObject::~DisplayableObject()
{
}
void DisplayableObject::virtDraw()
{
	if (isVisible())
	{
		for (int iX = m_iCurrentScreenX + m_iStartDrawPosX; iX < (m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth); iX++)
			for (int iY = m_iCurrentScreenY + m_iStartDrawPosY; iY < (m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight); iY++)
				m_pEngine->setForegroundPixel(iX, iY, m_iColour);
	}
}
void DisplayableObject::virtDoUpdate( int iCurrentTime )
{
}
void DisplayableObject::fixPosition()
{
	if ((m_iCurrentScreenX + m_iStartDrawPosX) < 0)
		m_iCurrentScreenX = -m_iStartDrawPosX;
	else if ((m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth) >= m_pEngine->getWindowWidth())
		m_iCurrentScreenX = m_pEngine->getWindowWidth() - m_iStartDrawPosX - m_iDrawWidth;
	if ((m_iCurrentScreenY + m_iStartDrawPosY) < 0)
		m_iCurrentScreenY = -m_iStartDrawPosY;
	else if ((m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight) >= m_pEngine->getWindowHeight())
		m_iCurrentScreenY = m_pEngine->getWindowHeight() - m_iStartDrawPosY - m_iDrawHeight;
}
void DisplayableObject::redrawDisplay() 
{ 
	m_pEngine->redrawDisplay(); 
}
void DisplayableObject::redrawRectangle()
{
	m_pEngine->redrawRectangle(m_iCurrentScreenX + m_iStartDrawPosX, m_iCurrentScreenY + m_iStartDrawPosY, m_iDrawWidth, m_iDrawHeight);
}
bool DisplayableObject::virtIsObjectInRedrawArea()
{
	if (m_iCurrentScreenX + m_iStartDrawPosX + m_iDrawWidth < m_pEngine->getRedrawRectVirtualLeft())
		return false; 
	if (m_iCurrentScreenX + m_iStartDrawPosX >= m_pEngine->getRedrawRectVirtualRight())
		return false; 
	if (m_iCurrentScreenY + m_iStartDrawPosY + m_iDrawHeight < m_pEngine->getRedrawRectVirtualTop())
		return false; 
	if (m_iCurrentScreenY + m_iStartDrawPosY >= m_pEngine->getRedrawRectVirtualBottom())
		return false; 
	return true;
}
