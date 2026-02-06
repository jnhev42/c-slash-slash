#pragma once
#include "header.h"
#include <vector>
#include <algorithm>
#include <functional>
#include "DisplayableObject.h"
class DisplayableObjectContainer
{
public:
	DisplayableObjectContainer( int iInitialSize = 0 )
		: m_bDrawableObjectsChanged(false),
		m_vecDisplayableObjects(iInitialSize),
		m_iCurrentItemIndex(0)
	{
	}
	virtual ~DisplayableObjectContainer()
	{
		destroyOldObjects(true);
	}
public:
	void createObjectArray(int iNumberObjects) 
	{ 
		destroyOldObjects(true);  
		m_vecDisplayableObjects.resize(iNumberObjects); 
		drawableObjectsChanged();
		m_iCurrentItemIndex = 0;
	}
	void storeObjectInArray(int iIndex, DisplayableObject* pObject) 
	{ 
		drawableObjectsChanged(); 
		m_vecDisplayableObjects[iIndex] = pObject; 
		m_iCurrentItemIndex = 0;
	}
	void clearContents()
	{
		m_vecDisplayableObjects.clear();
		m_vecDisplayableObjects.resize(0);
		m_iCurrentItemIndex = 0;
	}
	int getContentCount() const { return m_vecDisplayableObjects.size();  }
	DisplayableObject* getContentItem( int iIndex ) const { return m_vecDisplayableObjects[iIndex]; }
	DisplayableObject* getDisplayableObject(int iIndex) const
	{ 
		if (iIndex >= m_vecDisplayableObjects.size()) 
			return nullptr; 
		return m_vecDisplayableObjects[iIndex]; 
	}
	void appendObjectToArray(DisplayableObject* pObject) 
	{ 
		drawableObjectsChanged(); 
		m_vecDisplayableObjects.push_back(pObject); 
		m_iCurrentItemIndex = 0;
	}
	virtual void destroyOldObjects( bool dDelete )
	{
		drawableObjectsChanged();
		for (int i = 0; i < m_vecDisplayableObjects.size(); i++)
		{
			DisplayableObject* pOb = m_vecDisplayableObjects[i];
			m_vecDisplayableObjects[i] = nullptr;
			if (pOb != nullptr)
				if (dDelete && pOb->deleteOnRemoval())
					delete pOb;
		}
		m_iCurrentItemIndex = 0;
	}
	bool moveToLast(DisplayableObject* pObject)
	{
		m_iCurrentItemIndex = 0;
		drawableObjectsChanged();
		auto it = std::find(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), pObject);
		if (it != m_vecDisplayableObjects.end())
		{ 
			m_vecDisplayableObjects.erase(it); 
			m_vecDisplayableObjects.push_back(pObject); 
			pObject->redrawRectangle(); 
			return true;
		}
		return false; 
	}
	bool removeDisplayableObject( DisplayableObject* pObject)
	{
		m_iCurrentItemIndex = 0;
		drawableObjectsChanged();
		auto it = std::find(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), pObject);
		if (it != m_vecDisplayableObjects.end())
		{ 
			m_vecDisplayableObjects.erase(it); 
			return true;
		}
		return false;
	}
	void drawableObjectsChanged()
	{
		m_bDrawableObjectsChanged = true;
	}
	int getNonNullObjectContentCount() const
	{
		int iReturn = 0;
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [&iReturn](DisplayableObject* pdo) { if (pdo != nullptr) ++iReturn; });
		return iReturn;
	}
	void notifyAllObjects(int iSignalNumber, int x = 0, int y = 0) const
	{
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=](DisplayableObject* pdo) { if (pdo == nullptr) return; pdo->virtNotify(iSignalNumber, x, y); });
	}
	int notifyAllObjectsGetCountNonZero(int iSignalNumber, int x = 0, int y = 0) const
	{
		int iReturn = 0;
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=, &iReturn](DisplayableObject* pdo) { if (pdo == nullptr) return; if (pdo->virtNotify(iSignalNumber, x, y) != 0) iReturn++; });
		return iReturn;
	}
	int notifyAllObjectsGetSum(int iSignalNumber, int x = 0, int y = 0) const
	{
		int iReturn = 0;
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=, &iReturn](DisplayableObject* pdo) { if (pdo == nullptr) return; iReturn += pdo->virtNotify(iSignalNumber, x, y); });
		return iReturn;
	}
	int notifyAllObjectsGetMax(int iSignalNumber, int x = 0, int y = 0) const
	{
		int iReturn = INT_MIN;
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=, &iReturn](DisplayableObject* pdo) { if (pdo == nullptr) return; int ival = pdo->virtNotify(iSignalNumber, x, y); if (ival > iReturn) iReturn = ival; });
		return iReturn;
	}
	int notifyAllObjectsGetMin(int iSignalNumber, int x = 0, int y = 0) const
	{
		int iReturn = INT_MAX;
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), [=, &iReturn](DisplayableObject* pdo) { if (pdo == nullptr) return; int ival = pdo->virtNotify(iSignalNumber, x, y); if (ival < iReturn) iReturn = ival; });
		return iReturn;
	}
	void setAllObjectsVisible(bool bVisible) const
	{
		for (auto it = m_vecDisplayableObjects.begin(); it != m_vecDisplayableObjects.end(); it++)
			if (*it)
				(*it)->setVisible(bVisible);
	}
	DisplayableObject* getBottomObjectForNotifyValue(int iSignalNumber, int iValue, int x, int y) const
	{
		for (int i = 0; i < m_vecDisplayableObjects.size(); i++)
			if (m_vecDisplayableObjects[i])
				if (m_vecDisplayableObjects[i]->virtNotify(iSignalNumber, x, y) == iValue)
					return m_vecDisplayableObjects[i];
		return nullptr;
	}
	DisplayableObject* getTopObjectForNotifyValue(int iSignalNumber, int iValue, int x, int y) const
	{
		for (int i = m_vecDisplayableObjects.size() - 1; i >= 0; i--)
			if (m_vecDisplayableObjects[i])
				if (m_vecDisplayableObjects[i]->virtNotify(iSignalNumber, x, y) == iValue)
					return m_vecDisplayableObjects[i];
		return nullptr;
	}
	void applyToAll(std::function<void(DisplayableObject* ob)> f) const
	{
		std::for_each(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), f);
	}
	void shuffle()
	{
		std::random_shuffle(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end());
	}
	DisplayableObject* bookmarkGetCurrentObject()
	{
		if (m_iCurrentItemIndex >= m_vecDisplayableObjects.size())
			return nullptr;
		if (m_iCurrentItemIndex < 0)
			return nullptr;
		return m_vecDisplayableObjects[m_iCurrentItemIndex];
	}
	int bookmarkGetCurrentIndex()
	{
		if (m_iCurrentItemIndex >= m_vecDisplayableObjects.size())
			m_iCurrentItemIndex = 0;
		if (m_iCurrentItemIndex < 0)
			m_iCurrentItemIndex = 0;
		return m_iCurrentItemIndex;
	}
	bool bookmarkIncrement()
	{
		if (m_iCurrentItemIndex >= m_vecDisplayableObjects.size()-1)
		{
			m_iCurrentItemIndex = 0;
			return false;
		}
		++m_iCurrentItemIndex;
		if (m_vecDisplayableObjects[m_iCurrentItemIndex] == nullptr)
			return bookmarkIncrement(); 
		return true; 
	}
	bool bookmarkDecrement()
	{
		if (m_iCurrentItemIndex <= 0)
		{
			m_iCurrentItemIndex = 0;
			return false;
		}
		--m_iCurrentItemIndex;
		if (m_vecDisplayableObjects[m_iCurrentItemIndex] == nullptr)
			return bookmarkDecrement(); 
		return true; 
	}
	void bookmarkSet(int iIndex) { m_iCurrentItemIndex = iIndex; }
	bool bookmarkSetToLast()
	{
		m_iCurrentItemIndex = m_vecDisplayableObjects.size() - 1;
		return m_vecDisplayableObjects.size() >= 1; 
	}
protected:
	bool m_bDrawableObjectsChanged;
	std::vector<DisplayableObject*> m_vecDisplayableObjects;
	int m_iCurrentItemIndex;
};
