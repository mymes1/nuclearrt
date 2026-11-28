#include "DirectShowExtension.h"

#include "AudioBackend.h"
#include "Backend.h"
#include "SavePath.h"

void DirectShowExtension::Initialize()
{
	Playing = false;
	Loaded = false;
	MediaId = -1;
}

bool DirectShowExtension::LoadVideo(const std::string& path)
{
	// Paths from the game are Windows paths; anything relative is looked up in
	// the game's data directory the same way the other objects do.
	MediaPath = path;

	Loaded = !path.empty();
	Playing = false;

	return Loaded;
}

void DirectShowExtension::PlayVideo()
{
	if (!Loaded)
		return;

	Playing = true;

	// Music is played through the backend's file channel so it uses the same
	// mixer as the rest of the game.
	Application::Instance().GetBackend()->audio->PlaySampleFile(MediaPath, 0, Loop ? -1 : 1);
}

void DirectShowExtension::StopVideo()
{
	Playing = false;
	Position = 0;

	if (MediaId >= 0)
	{
		Application::Instance().GetBackend()->audio->StopSample(MediaId, false);
		MediaId = -1;
	}
	else
	{
		Application::Instance().GetBackend()->audio->DiscardSampleFile(MediaPath);
	}
}

void DirectShowExtension::PauseVideo()
{
	if (!Playing)
		return;

	Playing = false;

	if (MediaId >= 0)
		Application::Instance().GetBackend()->audio->PauseSample(MediaId, false, true);
}

void DirectShowExtension::SetInternalFlag(const CValue& flag, bool on)
{
	int index = flag.GetIntValue();
	if (index < 0 || index >= static_cast<int>(InternalFlags.size()))
		return;

	InternalFlags[index] = on;
}

void DirectShowExtension::DestroyVideo()
{
	StopVideo();

	Loaded = false;
	MediaPath.clear();
}
