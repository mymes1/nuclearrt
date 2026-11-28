#ifdef NUCLEAR_BACKEND_SDL3

#include "SDL3PlatformBackend.h"

#include <string>
#include <iostream>
#include <SDL3/SDL.h>
#include "SDL3Backend.h"
#include "TouchController.h"
#ifdef _DEBUG
#include "DebugUI.h"
#include "imgui.h"
#include <imgui_impl_sdl3.h>
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten/console.h>
#include <emscripten.h>
#endif

#if defined(PLATFORM_ANDROID)
#include <android/log.h>
#endif

void SDL3PlatformBackend::Initialize()
{
	//init persistent storage for web
#if defined(PLATFORM_WEB)
EM_ASM(
	FS.mkdir('/disk');
	FS.mount(IDBFS, {autoPersist: true}, '/disk');

	FS.syncfs(true, function (err) {
	});
);
#endif

#if defined(PLATFORM_ANDROID)
	// Keep the game running while Android pauses the activity (screen off, app
	// switch). The SDL event pump blocks instead of burning CPU in the
	// background, which keeps the app alive when the user comes back.
	SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "1");
	// Touch input has no hover, so a touch is reported as a mouse press +
	// release. Fusion games rely on the mouse position, keep it enabled.
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
#endif

	// Android has no directory to enumerate; the pak files are opened straight
	// out of the APK assets by PakFile::Load on that platform.
	if (!pakFile.Load(GetAssetsDirectory())) {
		Log("PakFile::Load Error: Failed to load assets file");
		return;
	}
}

bool SDL3PlatformBackend::ShouldQuit()
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
#ifdef _DEBUG
		// Process ImGui events
		if (DEBUG_UI.IsEnabled()) {
			ImGui_ImplSDL3_ProcessEvent(&event);
		}
		
		// Toggle debug UI with F1 key
		if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F1 && event.key.repeat == 0) {
			DEBUG_UI.ToggleEnabled();
		}
#endif
#if defined(PLATFORM_ANDROID)
		// Feed the on-screen controls. Fingers that belong to a pad are ignored
		// by the mouse state in SDL3InputBackend so a D-pad press does not also
		// click whatever is underneath it.
		if (event.type == SDL_EVENT_FINGER_DOWN || event.type == SDL_EVENT_FINGER_MOTION ||
			event.type == SDL_EVENT_FINGER_UP || event.type == SDL_EVENT_FINGER_CANCELED)
		{
			TouchController::Instance().HandleFingerEvent(event.tfinger);
			continue;
		}
#endif
		switch (event.type) {
			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				windowFocused = true;
				break;
			case SDL_EVENT_WINDOW_FOCUS_LOST:
				windowFocused = false;
				break;
			case SDL_EVENT_QUIT:
#if defined(PLATFORM_ANDROID)
				// Android can send a quit event when the activity is paused; only
				// stop the game when it is actually being destroyed.
				return false;
#else
				return true;
#endif
			case SDL_EVENT_GAMEPAD_ADDED:
				backend->GetInput()->gamepads.push_back(SDL_OpenGamepad(event.gdevice.which));
				break;
			case SDL_EVENT_GAMEPAD_REMOVED:
				SDL_CloseGamepad(backend->GetInput()->gamepads.back());
				backend->GetInput()->gamepads.pop_back();
				break;
		}
	}
	return false;
}

unsigned int SDL3PlatformBackend::GetTicks()
{
	return SDL_GetTicks();
}

float SDL3PlatformBackend::GetTimeDelta()
{
	static Uint32 previousTicks = SDL_GetTicks();
	Uint32 currentTicks = SDL_GetTicks();
	float delta = (currentTicks - previousTicks) / 1000.0f;
	previousTicks = currentTicks;
	return delta;
}

void SDL3PlatformBackend::Delay(unsigned int ms)
{
	SDL_Delay(ms);
}

std::string SDL3PlatformBackend::GetPlatformName()
{
#if defined(PLATFORM_WINDOWS)
	return "Windows";
#elif defined(PLATFORM_MACOS)
	return "macOS";
#elif defined(PLATFORM_LINUX)
	return "Linux";
#elif defined(PLATFORM_ANDROID)
	return "Android";
#elif defined(PLATFORM_WEB)
	return "Web";
#elif defined(PLATFORM_IOS)
	return "iOS";
#else
	return "Unknown";
#endif
}

std::string SDL3PlatformBackend::GetAssetsDirectory()
{
#if defined(PLATFORM_ANDROID)
	// SDL resolves relative paths against the APK assets on Android, so an
	// empty base path addresses the packaged assets.pak directly.
	return "";
#else
	return std::string(SDL_GetBasePath());
#endif
}

std::string SDL3PlatformBackend::GetAppDrive()
{
#if defined(PLATFORM_WINDOWS)
std::string basePath = SDL_GetBasePath();
	if (basePath.length() >= 2 && basePath[1] == ':') {
		return basePath.substr(0, 2);
	}
	return "";
#elif defined(PLATFORM_WEB)
	return "/disk";
#elif defined(PLATFORM_ANDROID)
	// Writable storage lives in the app's private files directory.
	const char* path = SDL_GetAndroidInternalStoragePath();
	return path ? std::string(path) : std::string("/");
#else
	return "/";
#endif
}

std::string SDL3PlatformBackend::GetAppDirectory()
{
#if defined(PLATFORM_WEB)
	return "/";
#elif defined(PLATFORM_ANDROID)
	const char* path = SDL_GetAndroidInternalStoragePath();
	return path ? std::string(path) + "/" : std::string("/");
#else
	std::string basePath = SDL_GetBasePath();
	size_t pos = basePath.find('/');
	if (pos != std::string::npos) {
		return basePath.substr(pos);
	}
	else {
		pos = basePath.find('\\');
		if (pos != std::string::npos) {
			return basePath.substr(pos);
		}
	}
	return basePath;
#endif
}

std::string SDL3PlatformBackend::GetAppPath()
{
#if defined(PLATFORM_WEB)
	return "/disk/";
#elif defined(PLATFORM_ANDROID)
	// Files written by the game (INI, arrays, saves) go to internal storage,
	// which is the only location that is writable without permissions.
	const char* path = SDL_GetAndroidInternalStoragePath();
	return path ? std::string(path) + "/" : std::string("/");
#else
	return SDL_GetBasePath();
#endif
}

void SDL3PlatformBackend::SetFullscreen(bool fullscreen)
{
	SDL_SetWindowFullscreen(backend->GetGraphics()->GetSDLWindow(), fullscreen);
}

void SDL3PlatformBackend::Log(std::string text) {
	#ifdef __EMSCRIPTEN__
	emscripten_console_log(text.c_str());
	#elif defined(PLATFORM_ANDROID)
	SDL_Log("%s", text.c_str());
	__android_log_print(ANDROID_LOG_INFO, "NuclearRT", "%s", text.c_str());
	#else
	SDL_Log("%s", text.c_str());
	#endif
}
#endif