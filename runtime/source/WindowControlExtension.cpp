#include "WindowControlExtension.h"

#include "Frame.h"

void WindowControlExtension::Initialize()
{
	RequestedWidth = 0;
	RequestedHeight = 0;
	RequestedX = 0;
	RequestedY = 0;
}

void WindowControlExtension::SetHorizontalSize(const CValue& value)
{
	RequestedWidth = value.GetIntValue();
}

void WindowControlExtension::SetVerticalSize(const CValue& value)
{
	RequestedHeight = value.GetIntValue();
}

void WindowControlExtension::SetHorizontalPosition(const CValue& value)
{
	RequestedX = value.GetIntValue();
}

void WindowControlExtension::SetVerticalPosition(const CValue& value)
{
	RequestedY = value.GetIntValue();
}

CValue WindowControlExtension::GetFrameWidth() const
{
	auto& frame = Application::Instance().GetCurrentFrame();
	if (!frame)
		return CValue(0);

	return CValue(frame->Width);
}

CValue WindowControlExtension::GetFrameHeight() const
{
	auto& frame = Application::Instance().GetCurrentFrame();
	if (!frame)
		return CValue(0);

	return CValue(frame->Height);
}
