#include "../src/header.h"

#include <ctime>
#include "../engine/oaml.h"

// Needs one of the following #includes, to include the class definition
#include "../old/Psyje8Engine.h"
#include "../engine/engine.h"
#include "../game//main_menu.h"


// This was only moved outside of main so that I can do some memory checking once it ends.
// Main calls this then checks for errors before ending.
int doProgram(int argc, char *argv[])
{ 
	int iResult = 0;
    Engine engine {
        {1.f}, {1200, 800},
    };
    engine.init();
    std::unique_ptr<Scene> test { new MainMenu { engine } };
    engine.swapScene(std::move(test));
    engine.run();
    engine.deinit();
	return iResult;
} // Main object (created on the stack) gets destroyed at this point, so it will free its memory





/* Separate main function, so we can check for memory leaks after objects are destroyed */
int main(int argc, char *argv[])
{
	// Send random number generator with current time
	::srand( (unsigned int)time(0));


    // Hint to SDL that this distro wants the DBUS shutdown on quit
    // Fixes memory leaks, approved by Chao Chen
#ifdef SDL_HINT_SHUTDOWN_DBUS_ON_QUIT
    SDL_SetHint(SDL_HINT_SHUTDOWN_DBUS_ON_QUIT, "1");
#endif

    int iResult = doProgram( argc, argv );


    // Free the cached images by destroying the image manager
	// Ensure that you do this AFTER the main object and any other objects have been destroyed
	// The game object is a stack object inside doProgram() so will have been 
	ImageManager::destroyImageManager();
	
	// Uncomment the following line to introduce a memory leak!
	// new int();
	// _CrtDumpMemoryLeaks() should make Visual studio tell you about memory leaks when it ends. 
	/* e.g.:
	Detected memory leaks!
		Dumping objects ->
	{189} normal block at 0x0358C828, 4 bytes long.
		Data: < > 00 00 00 00
		Object dump complete.
	*/

// Detect memory leaks on windows if building for debug (not release!)
#if defined(_MSC_VER)
#ifdef _DEBUG
	_CrtDumpMemoryLeaks();
#endif
#endif


	return iResult;
}
