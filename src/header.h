#if defined(_MSC_VER)
#pragma warning( disable : 4514 4710 4571 4774 5045 4668 4820 4625 4626 4996 5026 5027 26451 26812)
#ifdef _DEBUG
#include <crtdbg.h>
#endif
#include "SDL.h"
#include "SDL_ttf.h"
#include "SDL_surface.h"
#include "SDL_image.h"
#elif defined(__linux)
#include "SDL.h"
#include "SDL_ttf.h"
#include "SDL_surface.h"
#include "SDL_image.h"
#else
#ifndef _SDL_H
#include "SDL.h"
#include "SDL_ttf.h"
#include "SDL_image.h"
#endif
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <iostream>
#include <string>
#define SDL12_SDLK_NORMAL 127
#define SDL12_SDLK_LAST 255
#define AVOID_BLIT 0
#ifdef _DEBUG
#define CHECK_BLIT_SURFACE(a) a->checkBlitable()
#define CHECK_WRITE_SURFACE(a) a->checkWritable()
#else
#define CHECK_BLIT_SURFACE(a)
#define CHECK_WRITE_SURFACE(a)
#endif
