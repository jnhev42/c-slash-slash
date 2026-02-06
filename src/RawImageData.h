#pragma once
#include "header.h"
#include <map>
#include <string>
#include <memory>
class RawImageData
{
protected:
	int m_iWidth; 
	int m_iHeight; 
	unsigned int* m_aiPixels; 
	const std::string filename; 
	SDL_Surface* m_pImagesurface = nullptr;
	RawImageData(const RawImageData& src) = delete;
	RawImageData& operator= (const RawImageData& src) = delete;
public:
	RawImageData(std::string filename)
		: m_iWidth(0), m_iHeight(0), m_aiPixels(NULL), filename(filename), m_pImagesurface(nullptr)
	{}
	~RawImageData()
	{
		freeSurface();
	}
	SDL_Surface* getSurface() 
	{
		return m_pImagesurface;
	}
	void freeSurface()
	{
		if (m_pImagesurface != nullptr)
		{
			SDL_FreeSurface(m_pImagesurface);
			m_pImagesurface = nullptr;
			m_aiPixels = nullptr;
		}
		else if (m_aiPixels != NULL)
		{
			delete[] m_aiPixels;
			m_aiPixels = nullptr;
		}
	}
	int getWidth() const { return m_iWidth; }
	int getHeight() const { return m_iHeight; }
	int getRawPixelColour(int iX, int iY) const { return 0xffffff & (m_aiPixels[(iY%m_iHeight) * m_iWidth + (iX%m_iWidth)]); }
	static int getXForRotationAndCrop(int iImageWidth, int iX, int iY, int iRotation, int iCropLeft, int iCropTop)
	{
		switch ((iRotation + 4) % 4)
		{
		default: return iX + iCropLeft;
		case 1: return iY + iCropTop;
		case 2: return iImageWidth - 1 - iX - iCropLeft;
		case 3: return iImageWidth - 1 - iY - iCropTop;
		}
	}
	static int getYForRotationAndCrop(int iImageHeight, int iX, int iY, int iRotation, int iCropLeft, int iCropTop)
	{
		switch ((iRotation + 4) % 4)
		{
		default: return iY + iCropTop;
		case 1: return iImageHeight - 1 - iCropLeft - iX;
		case 2: return iImageHeight - 1 - iY - iCropTop;
		case 3: return iX + iCropLeft;
		}
	}
	bool loadImage(std::string strFileName, int num90degRotations = 0, int cropTop = 0, int cropBottom = 0, int cropLeft = 0, int cropRight = 0, bool cacheSurface = false)
	{
		const char* szFileName = strFileName.c_str();
		SDL_Surface* loadedSurface = IMG_Load(szFileName);
		if (loadedSurface != nullptr)
		{
			SDL_Surface* tempSurface = SDL_CreateRGBSurface(
					SDL_SWSURFACE, loadedSurface->w, loadedSurface->h, 32,
					0x00ff0000, 0x0000ff00, 0x000000ff, 0xff000000);
			SDL_BlitSurface(loadedSurface, NULL, tempSurface, NULL);
			SDL_FreeSurface(loadedSurface);
			if ((num90degRotations % 2) == 1)
			{
				m_iWidth = tempSurface->h - cropTop - cropBottom;
				m_iHeight = tempSurface->w - cropLeft - cropRight;
			}
			else
			{
				m_iWidth = tempSurface->w - cropLeft - cropRight;
				m_iHeight = tempSurface->h - cropTop - cropBottom;
			}
			freeSurface();
			m_pImagesurface = SDL_CreateRGBSurface( SDL_SWSURFACE, m_iWidth, m_iHeight, 32, 0x00ff0000, 0x0000ff00, 0x000000ff, 0xff000000);
			if (m_pImagesurface == nullptr)
			{
				printf("Error creating surface in RawImage::loadImage() !");
			}
			else
			{
				m_aiPixels = (unsigned int*)m_pImagesurface->pixels;
				int iIntsPerScreenRow = tempSurface->pitch / sizeof(unsigned int);
				for (int iY = 0; iY < m_iHeight; iY++)
				{
					for (int iX = 0; iX < m_iWidth; iX++)
					{
						m_aiPixels[iY * m_iWidth + iX]
							= 0xff000000 | (((unsigned int *)tempSurface->pixels)[getXForRotationAndCrop(tempSurface->w, iX, iY, num90degRotations, cropLeft, cropTop)
								+ getYForRotationAndCrop(tempSurface->h, iX, iY, num90degRotations, cropLeft, cropTop) * iIntsPerScreenRow]);
					}
				}
                SDL_FreeSurface(tempSurface);
				return true;
			}
            SDL_FreeSurface(tempSurface);
		}
		return false;
	}
	void setTransparentColour(unsigned int colour)
	{
		colour = colour & 0xffffff; 
		for (int iY = 0; iY < m_iHeight; iY++)
			for (int iX = 0; iX < m_iWidth; iX++)
				if ( (m_aiPixels[iY * m_iWidth + iX] & 0xffffff) == colour)
					m_aiPixels[iY * m_iWidth + iX] = m_aiPixels[iY * m_iWidth + iX] & 0xffffff;
				else
					m_aiPixels[iY * m_iWidth + iX] = m_aiPixels[iY * m_iWidth + iX] | 0xff000000;
	}
	void setOpaque()
	{
		unsigned int * p = m_aiPixels;
		for (int iPixel = 0; iPixel < m_iHeight*m_iWidth; iPixel++, p++)
			(*p)=(*p) | 0xff000000;
	}
	void setAlpha( unsigned int alpha )
	{
		unsigned int * p = m_aiPixels;
		alpha = alpha << 24;
		for (int iPixel = 0; iPixel < m_iHeight*m_iWidth; iPixel++, p++)
			(*p) = ((*p) & 0xffffff) | alpha;
	}
	bool isLoaded() const { return m_aiPixels != NULL; }
	const std::string& getImageURL() { return filename; }
};
