#include "ViewportExtension.h"

#include "Application.h"
#include "Frame.h"
#include "GraphicsBackend.h"

void ViewportExtension::Initialize()
{
	Visible = true;
}

void ViewportExtension::SetSourceRegion(const CValue& x, const CValue& y, const CValue& width, const CValue& height)
{
	SourceX = x.GetIntValue();
	SourceY = y.GetIntValue();
	SourceWidth = width.GetIntValue();
	SourceHeight = height.GetIntValue();
}

void ViewportExtension::Draw(int scrollX, int scrollY)
{
	if (!Visible || Width <= 0 || Height <= 0)
		return;

	// The viewport shows the frame itself, so there is no texture to sample;
	// clipping to the rectangle is what makes the region visible. When a source
	// region is set the viewport shows that part of the frame, offset inside the
	// viewport rectangle.
	int x = GetX().GetIntValue() - scrollX;
	int y = GetY().GetIntValue() - scrollY;

	int offsetX = 0;
	if (SourceWidth > 0 && Width != SourceWidth)
		offsetX = SourceX;

	if (HorizontalFlip)
	{
		x += Width;
	}

	Application::Instance().GetBackend()->graphics->DrawEffectRect(
		x + offsetX,
		y + SourceY,
		Width,
		Height,
		0xFFFFFF,
		0,
		0,
		effectInstance);
}
