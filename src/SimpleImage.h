#pragma once
#include "header.h"
#include <memory>
#include "RawImageData.h"
class DrawingSurface;
class BaseEngine;
class ImagePixelMapping;
class SimpleImage
{
public:
	SimpleImage();
	SimpleImage(std::shared_ptr<RawImageData> theData);
	~SimpleImage()
	{
		if (m_pRescaleSurface != nullptr)
		{
			SDL_FreeSurface(m_pRescaleSurface);
			m_pRescaleSurface = nullptr;
		}
	}
	bool exists() const;
	int getWidth() const { return theData->getWidth(); }
	int getHeight() const { return theData->getHeight(); }
	int getPixelColour(int x, int y) const { return theData->getRawPixelColour(x, y); }
	void renderImage(DrawingSurface* pTarget,
		int iXSource, int iYSource,
		int iXTarget, int iYTarget,
		int iWidth, int iHeight) const;
	void renderImageWithMask(DrawingSurface* pTarget,
		int iXSource, int iYSource,
		int iXTarget, int iYTarget,
		int iWidth, int iHeight,
		int iMaskColour = -1) const;
	void renderImageWithMaskAndTransparency(DrawingSurface* pTarget,
		int iXSource, int iYSource,
		int iXTarget, int iYTarget,
		int iWidth, int iHeight,
		int iMaskColour, int opacityPercentage ) const;
	void renderImageBlit(BaseEngine* pEngine, DrawingSurface* pTarget,
		int iXDrawLocation, int iYDrawLocation, int iTargetWidth, int iTargetHeight,
		int iLeftInImage, int iTopInImage, int iWidthInImage, int iHeightInImage);
	static bool adjustXYWidthHeight(DrawingSurface* pTarget,
		int& iXSource, int& iYSource,
		int& iXTarget, int& iYTarget,
		int& iWidth, int& iHeight);
	void setTransparencyColour(int colour)
	{
		m_iTransparencyColour = colour;
		if (m_iTransparencyColour == -1)
			getTheData()->setOpaque();
		else
			getTheData()->setTransparentColour(m_iTransparencyColour);
	}
	void setRawImageData(std::shared_ptr<RawImageData> data)
	{
		theData = data;
	}
	std::shared_ptr<RawImageData> getRawImageData()
	{
		return theData;
	}
	const std::shared_ptr<RawImageData>& getTheData() const { return theData; }
	const std::string getImageURL() { if (theData == nullptr) return ""; else return theData->getImageURL(); }
	void renderImageApplyingMapping(BaseEngine* pEngine, DrawingSurface* pTarget,
		int iXDrawLocation, int iYDrawLocation, int iWidth, int iHeight,
		ImagePixelMapping* mapping) const;
protected:
	int m_iTransparencyColour;
	std::shared_ptr<RawImageData> theData;
	SDL_Surface* m_pRescaleSurface;
};
