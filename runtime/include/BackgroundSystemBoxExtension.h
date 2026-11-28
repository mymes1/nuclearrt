#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Background System Box: a resizable coloured box used as a background. It can
// be hidden, shown, recoloured and moved like any other object.
class BackgroundSystemBoxExtension : public Extension {
public:
	BackgroundSystemBoxExtension(unsigned int objectInfoHandle, int type, std::string name, int width, int height, int fillColor)
		: Extension(objectInfoHandle, type, name), Width(width), Height(height), FillColor(fillColor) {}

	void Initialize() override;
	void Draw(int scrollX, int scrollY) override;

	void ShowImage();
	void HideImage();

	void SetFillColor(const CValue& color);

	int Width = 0;
	int Height = 0;
	int FillColor = 0;

	// "Add to debugger" only affects the editor, but the flag is kept so the
	// action is not silently dropped when the game asks for it.
	bool Debug = false;
};
