#include "SubApplicationExtension.h"

#include <filesystem>

#include "Application.h"
#include "Backend.h"
#include "Frame.h"
#include "PlatformBackend.h"
#include "SavePath.h"

void SubApplicationExtension::Initialize()
{
	// Nothing is loaded until the game points the object at a file.
	Visible = true;
	Running = false;
	ApplicationExists = false;
}

void SubApplicationExtension::SetApplication(const CValue& path)
{
	ApplicationPath = path.GetStringValue();

	// A running application cannot be swapped underneath itself.
	Running = false;

	ApplicationExists = IsApplicationAvailable();
}

void SubApplicationExtension::ResumeApplication()
{
	// Only an application that is actually present can be resumed. When the file
	// is missing the object stays dormant, which is what the game's
	// "NOT File: ... exists" branches expect.
	Running = ApplicationExists;

	auto backend = Application::Instance().GetBackend();
	if (!Running)
	{
		if (backend && backend->platform)
			backend->platform->Log("Sub-Application: cannot resume \"" + ApplicationPath + "\", file not found");
		return;
	}

	// The expansion is a separate Fusion application. This runtime does not
	// execute one, so record the attempt rather than pretending it worked.
	if (backend && backend->platform)
		backend->platform->Log("Sub-Application: \"" + ApplicationPath + "\" found, but embedded applications are not executed");
}

void SubApplicationExtension::StopApplication()
{
	Running = false;
}

bool SubApplicationExtension::IsApplicationAvailable() const
{
	if (ApplicationPath.empty())
		return false;

	std::error_code ec;
	return std::filesystem::is_regular_file(SavePath::Resolve(ApplicationPath), ec) && !ec;
}

void SubApplicationExtension::Draw(int scrollX, int scrollY)
{
	if (!Visible)
		return;

	// A dormant sub-application draws nothing. The game destroys these objects
	// whenever the expansion is absent, so an empty rectangle is the correct
	// appearance in the normal (no expansion) case.
	//
	// When an application were running it would occupy this rectangle and render
	// into it. Nothing is rendered there today, so the area is left untouched
	// rather than filled with a placeholder that would mask the frame behind it.
	(void)scrollX;
	(void)scrollY;
}
