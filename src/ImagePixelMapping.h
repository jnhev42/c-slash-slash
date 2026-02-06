#pragma once
#include "SimpleImage.h"
class ImagePixelMapping
{
public:
	virtual bool mapCoordinates(double& x, double& y, const SimpleImage& image) = 0;
	virtual bool changePixelColour(int x, int y, int& colour, DrawingSurface* pTarget)
	{ 
		return true; 
	}
};
class CroppedImagePixelMapping : public ImagePixelMapping
{
public:
	virtual bool mapCoordinates(double& x, double& y, const SimpleImage& image) override
	{
		if (x < 0) return false;
		if (y < 0) return false;
		if (x >= (image.getWidth() - 0.5)) return false;
		if (y >= (image.getHeight() - 0.5)) return false;
		return true;
	}
};
class ImagePixelMappingShiftXY : public ImagePixelMapping
{
public:
	ImagePixelMappingShiftXY(double x, double y)
		: xShift(x), yShift(y)
	{
	}
	virtual bool mapCoordinates(double& x, double& y, const SimpleImage& image) override
	{
		if (x < 0) return false;
		if (y < 0) return false;
		if (x >= (image.getWidth() - 0.5)) return false;
		if (y >= (image.getHeight() - 0.5)) return false;
		x += xShift;
		y += yShift;
		while (x > image.getWidth())
			x -= image.getWidth();
		while (x < 0)
			x += image.getWidth();
		while (y > image.getHeight())
			y -= image.getHeight();
		while (y < 0)
			y += image.getHeight();
		return true;
	}
	double getXShift() { return xShift; }
	double getYShift() { return yShift; }
	void setXShift( double x ) { xShift = x; }
	void setYShift( double y ) { yShift = y; }
protected: 
	double xShift;
	double yShift;
};
class ImagePixelMappingRotate : public ImagePixelMapping
{
public:
	ImagePixelMappingRotate(double r)
		: rotation(r)
	{
	}
	virtual bool mapCoordinates(double& x, double& y, const SimpleImage& image) override
	{
		if (x < 0) return false;
		if (y < 0) return false;
		if (x >= (image.getWidth() - 0.5)) return false;
		if (y >= (image.getHeight() - 0.5)) return false;
		x -= image.getWidth() / 2;
		y -= image.getHeight() / 2;
		double dAngle = atan(y / (x + 0.0001));
		if (x < 0)
			dAngle += M_PI;
		double hyp = ::sqrt(x*x + y * y);
		dAngle += (double)rotation;
		x = hyp * ::cos(dAngle);
		y = hyp * ::sin(dAngle);
		x += image.getWidth() / 2;
		y += image.getHeight() / 2;
		if (x < 0) return false;
		if (y < 0) return false;
		if (x >= (image.getWidth() - 0.5)) return false;
		if (y >= (image.getHeight() - 0.5)) return false;
		return true;
	}
	double getRotation() { return rotation; }
	void setRotation(double r) { rotation = r; }
protected:
	double rotation;
};
class ImagePixelMappingRotateAndColour : public ImagePixelMappingRotate
{
public:
	ImagePixelMappingRotateAndColour(double r , int iRotationCentreX, int iRotationCentreY )
		: ImagePixelMappingRotate(r), m_iRotationCentreX(iRotationCentreX), m_iRotationCentreY(iRotationCentreY),
		m_iTransparencyColour(-1),
		m_iEverySecondPixelColour(-1), m_iEveryThirdPixelColour(-1), m_iEveryFourthPixelColour(-1),
		m_iMergeColour(-1), m_iMergePercentage(-1), m_iBrightnessPercentage(100),
		m_iSourceShiftX(0), m_iSourceShiftY(0)
	{
	}
	ImagePixelMappingRotateAndColour()
		: ImagePixelMappingRotate(0), m_iRotationCentreX(0), m_iRotationCentreY(0),
		m_iTransparencyColour(-1),
		m_iEverySecondPixelColour(-1), m_iEveryThirdPixelColour(-1), m_iEveryFourthPixelColour(-1),
		m_iMergeColour(-1), m_iMergePercentage(-1), m_iBrightnessPercentage(100),
		m_iSourceShiftX(0), m_iSourceShiftY(0)
		{
		}
	virtual ~ImagePixelMappingRotateAndColour()
	{
	}
	virtual bool mapCoordinates(double& x, double& y, const SimpleImage& image) override
	{
		x += m_iSourceShiftX;
		y += m_iSourceShiftY;
		if (x < 0) return false;
		if (y < 0) return false;
		if (x >= (image.getWidth() - 0.5)) return false;
		if (y >= (image.getHeight() - 0.5)) return false;
		if (rotation > 0)
		{	
			x -= m_iRotationCentreX;
			y -= m_iRotationCentreY;
			double dAngle = atan(y / (x + 0.0001));
			if (x < 0)
				dAngle += M_PI;
			double hyp = ::sqrt(x*x + y * y);
			dAngle += (double)rotation;
			x = hyp * ::cos(dAngle);
			y = hyp * ::sin(dAngle);
			x += m_iRotationCentreX;
			y += m_iRotationCentreY;
			if (x < 0) return false;
			if (y < 0) return false;
			if (x >= (image.getWidth() - 0.5)) return false;
			if (y >= (image.getHeight() - 0.5)) return false;
		}
		return true;
	}
	virtual bool changePixelColour(int x, int y, int& iNewColour, DrawingSurface* pTarget) override
	{
		if ( (m_iTransparencyColour != -1) && (iNewColour == m_iTransparencyColour) )
			return false; 
		int iBackgroundColour = pTarget->getPixel(x, y);
		if ((m_iEverySecondPixelColour != -1) && ((x + y) % 2 == 0))
			iNewColour = m_iEverySecondPixelColour;
		if ((m_iEveryThirdPixelColour != -1) && ((x + y) % 3 == 0))
			iNewColour = m_iEveryThirdPixelColour;
		if ((m_iEveryFourthPixelColour != -1) && ((x + 2*y) % 4 == 0))
			iNewColour = m_iEveryFourthPixelColour;
		if ((m_iBrightnessPercentage < 100) || (m_iMergeColour != -1))
		{
			if (m_iBrightnessPercentage < 0)
				m_iBrightnessPercentage = 0;
			if (m_iBrightnessPercentage > 100)
				m_iBrightnessPercentage = 100;
			double dR = ((0xFF & (iNewColour >> 16)) * m_iBrightnessPercentage) / 100.0;
			double dG = ((0xFF & (iNewColour >> 8)) * m_iBrightnessPercentage) / 100.0;
			double dB = ((0xFF & iNewColour) * m_iBrightnessPercentage) / 100.0;
			if (m_iMergeColour != -1)
			{
				int colour = m_iMergeColour;
				if (colour == -2) colour = iBackgroundColour;
				if (m_iMergePercentage < 0) m_iMergePercentage = 0;
				if (m_iMergePercentage > 100) m_iMergePercentage = 100;
				dR = (dR*m_iMergePercentage + (double)(colour >> 16 & 0xff)*(100 - m_iMergePercentage)) / 100.0;
				dG = (dG*m_iMergePercentage + (double)(colour >> 8 & 0xff)*(100 - m_iMergePercentage)) / 100.0;
				dB = (dB*m_iMergePercentage + (double)(colour & 0xff)*(100 - m_iMergePercentage)) / 100.0;
			}
			if (dR > 255) dR = 255;
			if (dG > 255) dG = 255;
			if (dB > 255) dB = 255;
			iNewColour = ((((int)(dR + 0.5)) & 0xFF) << 16)
				+ ((((int)(dG + 0.5)) & 0xFF) << 8)
				+ ((((int)(dB + 0.5)) & 0xFF));
		}
		return true; 
	}
	void setRotationCentre(int x, int y) 
	{
		m_iRotationCentreX = x; 
		m_iRotationCentreY = y;
	}
	void setTransparencyColour(int iColour)
	{
		m_iTransparencyColour = iColour;
	}
	void setBrightnessPercentage(int iPercentage)
	{
		m_iBrightnessPercentage = iPercentage;
	}
	void setMergePercentage(int iPercentage, int iMergeColour = -2 )
	{
		m_iMergePercentage = iPercentage;
		m_iMergeColour = iMergeColour; 
	}
	void setNthPixelColours(int iSecond, int iThird = -1, int iFourth = -1)
	{
		m_iEverySecondPixelColour = iSecond;
		m_iEveryThirdPixelColour = iThird;
		m_iEveryFourthPixelColour = iFourth;
	}
	void setTopLeftPositionInImage(int iX, int iY)
	{
		m_iSourceShiftX = iX;
		m_iSourceShiftY = iY;
	}
protected:
	int m_iRotationCentreX;
	int m_iRotationCentreY;
	int m_iTransparencyColour;
	int m_iBrightnessPercentage; 
	int m_iEverySecondPixelColour; 
	int m_iEveryThirdPixelColour; 
	int m_iEveryFourthPixelColour; 
	int m_iMergeColour; 
	int m_iMergePercentage;
	int m_iSourceShiftX;
	int m_iSourceShiftY;
};
