// SDL provides the platform entry points for these platforms:
//  - iOS: SDL installs its own UIApplicationDelegate main and calls SDL_main.
//  - Android: SDLActivity (Java) loads libmain.so and calls the exported
//    SDL_main function, so there is no process main() at all.
#if (defined(PLATFORM_IOS) || defined(PLATFORM_ANDROID)) && defined(NUCLEAR_BACKEND_SDL3)
#include <SDL3/SDL_main.h>
#endif

#include "Application.h"

#if defined(_MSC_VER) && !defined(_DEBUG)
#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
#endif

// On Android and iOS SDL_main.h renames this to SDL_main and exports it.
int main(int argc, char *argv[])
{
	Application& app = Application::Instance();
	app.Initialize();
	app.Run();
	return 0;
}
