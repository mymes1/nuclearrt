#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Sub-Application: a built in Fusion object that hosts another application
// inside a frame. Sonic Classic uses it to load its level expansions
// ("LevelExpansion.ccn", "Sonic1Expansion.ccn") and destroys them again when the
// file is not installed, falling back to the normal level select.
//
// Running a Fusion frame out of a separate file is not something this runtime
// does, so the object is modelled rather than executed. It remembers the
// application it was pointed at, reports whether that file exists, and draws a
// "missing" panel while no application is running. The game's own events do the
// rest: they test the file with the File object and destroy these objects when
// the expansion is absent, so the fallback path stays intact.
class SubApplicationExtension : public Extension {
public:
	SubApplicationExtension(unsigned int objectInfoHandle, int type, std::string name, int width, int height, int startFrame)
		: Extension(objectInfoHandle, type, name), Width(width), Height(height), StartFrame(startFrame) {}

	void Initialize() override;
	void Draw(int scrollX, int scrollY) override;

	// Set application <path>: remembers what the object was pointed at. The path
	// is resolved through SavePath the same way the File object resolves it, so
	// the existence test agrees with the game's File: ... exists condition.
	void SetApplication(const CValue& path);
	void ResumeApplication();
	void StopApplication();

	bool IsApplicationAvailable() const;
	bool IsRunning() const { return Running; }

	const std::string& GetApplicationPath() const { return ApplicationPath; }

	int Width = 0;
	int Height = 0;
	int StartFrame = 0;

private:
	std::string ApplicationPath;
	bool Running = false;
	bool ApplicationExists = false;
};
