#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Viewport: an on screen region that shows a section of the frame, used for the
// scrolling backgrounds in the level frames. It can be resized, aimed at a
// source region and mirrored horizontally.
class ViewportExtension : public Extension {
public:
	ViewportExtension(unsigned int objectInfoHandle, int type, std::string name, int width, int height)
		: Extension(objectInfoHandle, type, name), Width(width), Height(height) {}

	void Initialize() override;
	void Draw(int scrollX, int scrollY) override;

	void SetWidth(const CValue& width) { Width = width.GetIntValue(); }
	void SetHeight(const CValue& height) { Height = height.GetIntValue(); }

	void SetSourceRegion(const CValue& x, const CValue& y, const CValue& width, const CValue& height);
	void SetHorizontalFlip(const CValue& enabled) { HorizontalFlip = enabled.GetIntValue() != 0; }

	void BringToFront() { FixedValue = 0; }

	int Width = 0;
	int Height = 0;

	int SourceX = 0;
	int SourceY = 0;
	int SourceWidth = 0;
	int SourceHeight = 0;

	bool HorizontalFlip = false;
};
