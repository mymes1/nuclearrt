#include "TextBlitterExtension.h"

#include <sstream>

#include "Application.h"
#include "Frame.h"
#include "GraphicsBackend.h"

void TextBlitterExtension::Initialize()
{
	Visible = true;
}

void TextBlitterExtension::SetText(const std::string& text)
{
	Text = text;
}

CValue TextBlitterExtension::GetNumLines() const
{
	int lines = 1;
	for (char c : Text)
	{
		if (c == '\n')
			lines++;
	}

	return CValue(lines);
}

void TextBlitterExtension::Draw(int scrollX, int scrollY)
{
	if (!Visible || Text.empty())
		return;

	FontInfo* font = FontBank::Instance().GetFont(FontHandle);
	if (font == nullptr)
		return;

	// Left aligned, vertically centred, matching how the blitter lays a single
	// line of text out in its own frame.
	const unsigned char horizontalAlignment = 0;
	const unsigned char verticalAlignment = 1;

	Application::Instance().GetBackend()->graphics->DrawText(
		font,
		GetX().GetIntValue() - scrollX,
		GetY().GetIntValue() - scrollY,
		Width,
		Height,
		horizontalAlignment,
		verticalAlignment,
		RGBCoefficient,
		Text,
		Handle,
		RGBCoefficient,
		InkEffect,
		static_cast<unsigned char>(SemiTransparency),
		effectInstance);
}
