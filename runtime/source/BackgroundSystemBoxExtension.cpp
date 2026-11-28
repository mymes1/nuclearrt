#include "BackgroundSystemBoxExtension.h"

#include "GraphicsBackend.h"
#include "Shape.h"

void BackgroundSystemBoxExtension::Initialize()
{
	Visible = true;
}

void BackgroundSystemBoxExtension::ShowImage()
{
	Visible = true;
}

void BackgroundSystemBoxExtension::HideImage()
{
	Visible = false;
}

void BackgroundSystemBoxExtension::SetFillColor(const CValue& color)
{
	FillColor = color.GetIntValue();
}

void BackgroundSystemBoxExtension::Draw(int scrollX, int scrollY)
{
	if (!Visible)
		return;

	if (Width <= 0 || Height <= 0)
		return;

	// The box is a solid rectangle; reuse the backdrop path so it goes through
	// the same ink effects and scaling as every other shape.
	Shape shape(false, false, 0, 0, 0, 1, FillColor & 0xFFFFFF, FillColor & 0xFFFFFF, false, 0);
	Application::Instance().GetBackend()->graphics->DrawQuickBackdrop(
		GetX().GetIntValue() - scrollX,
		GetY().GetIntValue() - scrollY,
		Width,
		Height,
		&shape);
}
