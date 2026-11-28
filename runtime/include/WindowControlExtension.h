#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Window Control: resizes and repositions the game window. The game uses it to
// apply the screen size stored in its INI file and to centre the window.
//
// On Android there is only one surface, so the size is applied to the viewport
// the frame is drawn into rather than to a desktop window.
class WindowControlExtension : public Extension {
public:
	WindowControlExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	void SetHorizontalSize(const CValue& value);
	void SetVerticalSize(const CValue& value);
	void SetHorizontalPosition(const CValue& value);
	void SetVerticalPosition(const CValue& value);

	CValue GetFrameWidth() const;
	CValue GetFrameHeight() const;

	// Sizes and positions requested by the game, kept even on platforms where
	// there is no window to apply them to.
	int RequestedWidth = 0;
	int RequestedHeight = 0;
	int RequestedX = 0;
	int RequestedY = 0;
};
