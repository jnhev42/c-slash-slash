#pragma once
#include <map>
#include <string>
#include <memory>
#include "SimpleImage.h"
class ImageManager
{
	std::map<std::string, std::weak_ptr<RawImageData> > images;
	std::map<std::string, std::shared_ptr<RawImageData> > permanentlyLoadedImages;
public:
	static ImageManager* get()
	{
		if (g_pManager == nullptr)
			g_pManager = new ImageManager();
		return g_pManager;
	}
	static SimpleImage loadImage(std::string imageURL, bool loadPermanently = false)
	{
		return ImageManager::get()->getImagebyURL(imageURL, true, loadPermanently);
	}
	static void destroyImageManager()
	{
		if (g_pManager == nullptr)
			return;
		delete g_pManager;
		g_pManager = nullptr;
	}
private:
	static ImageManager* g_pManager;
public:
	ImageManager()
	{
	}
	std::shared_ptr<RawImageData> getImagePtrbyURL(std::string imageURL, bool loadIfNotLoaded = false, bool loadPermanently = false)
	{
		auto iter = images.find(imageURL);
		if (iter != images.end())
		{
			auto weak = iter->second; 
			if (weak.expired())
			{
				images.erase(iter);
			}
			else
			{
				auto shared = weak.lock(); 
				return shared; 
			}
		}
		if (loadIfNotLoaded)
		{
			std::cout << "\t\t+++ Load image: " << imageURL << std::endl;
			auto newSharedPtr = loadAsNew(imageURL); 
			if (newSharedPtr != nullptr)
			{
				std::weak_ptr<RawImageData> weak = newSharedPtr; 
				images.insert(std::pair<std::string, std::weak_ptr<RawImageData>>(imageURL, weak));
				if (loadPermanently) 
					permanentlyLoadedImages.insert(std::pair<std::string, std::shared_ptr<RawImageData>>(imageURL, newSharedPtr));
			}
			else
			{
				std::cout << "ImageManager::getImagePtrbyURL() : Failed to load image " << imageURL << std::endl;
			}
			return newSharedPtr; 
		}
		return nullptr; 
	}
	SimpleImage getImagebyURL(std::string imageURL, bool loadIfNotLoaded = false, bool loadPermanently = false)
	{
		return SimpleImage(getImagePtrbyURL(imageURL, loadIfNotLoaded, loadPermanently));
	}
	bool setPermanentlyLoaded(std::string imageURL, bool makePermanent = true)
	{
		if (makePermanent == false)
		{	
			auto iter = permanentlyLoadedImages.find(imageURL);
			if (iter != permanentlyLoadedImages.end())
			{
				permanentlyLoadedImages.erase(iter);
				return true;
			}
			return false; 
		}
		else
		{	
			auto iter = permanentlyLoadedImages.find(imageURL);
			if (iter != permanentlyLoadedImages.end())
				return true;
			auto iter2 = images.find(imageURL);
			if (iter2 != images.end())
			{
				permanentlyLoadedImages.insert(std::pair<std::string, std::shared_ptr<RawImageData>>(iter2->first, iter2->second.lock()));
				return true;
			}
			return false;
		}
	}
	std::shared_ptr<RawImageData> loadAsNew(std::string imageURL)
	{
		int cropLeft = 0, cropRight = 0, cropTop = 0, cropBottom = 0;
		RawImageData* pData = new RawImageData(imageURL);
		if (pData->loadImage(imageURL, 0, cropTop, cropBottom, cropLeft, cropRight))
		{
			return std::shared_ptr<RawImageData>(pData);
		}
		printf( "Failed to load image %s\n", imageURL.c_str() );
		delete pData; 
		return nullptr;
	}
};
