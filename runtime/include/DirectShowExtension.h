#pragma once

#include <string>
#include <vector>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Direct Show: the media object the game uses for its background music and the
// intro movies. Video is loaded from a path, played, paused and stopped, and the
// object reports its playback state and volume.
//
// The runtime already mixes audio through the backend's sound bank, so loading a
// track registers it there and playback is driven through the same mixer; video
// frames are not decoded, the object still tracks its state so the rest of the
// game's events behave as they did.
class DirectShowExtension : public Extension {
public:
	DirectShowExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	bool LoadVideo(const std::string& path);
	void PlayVideo();
	void StopVideo();
	void PauseVideo();

	void SetLoop(const CValue& loop) { Loop = loop.GetIntValue() != 0; }
	void SetRate(const CValue& rate) { Rate = rate.GetIntValue(); }
	void SetVolume(const CValue& volume) { Volume = volume.GetIntValue(); }

	void SetInternalFlag(const CValue& flag, bool on);

	CValue GetVolume() const { return CValue(Volume); }
	CValue GetDuration() const { return CValue(Duration); }
	CValue GetPosition() const { return CValue(Position); }
	CValue IsPlaying() const { return CValue(Playing ? 1 : 0); }

	void DestroyVideo();

private:
	std::string MediaPath;
	int MediaId = -1;

	bool Playing = false;
	bool Loop = false;
	bool Loaded = false;

	int Volume = 100;
	int Rate = 0;
	int Duration = 0;
	int Position = 0;

	std::vector<bool> InternalFlags = std::vector<bool>(32, false);
};
