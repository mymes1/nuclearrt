#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"
#include "FontBank.h"

// Text Blitter: draws text with an explicit font, colour and ink effect. Games
// use it for titles and large text where the regular String object is not
// flexible enough.
class TextBlitterExtension : public Extension {
public:
	TextBlitterExtension(unsigned int objectInfoHandle, int type, std::string name, int fontHandle, int width, int height)
		: Extension(objectInfoHandle, type, name), FontHandle(fontHandle), Width(width), Height(height) {}

	void Initialize() override;
	void Draw(int scrollX, int scrollY) override;

	void SetText(const std::string& text);
	const std::string& GetText() const { return Text; }

	void SetInkEffect(const CValue& effect) { InkEffect = effect.GetIntValue(); }
	void SetSemiTransparency(const CValue& value) { SemiTransparency = value.GetIntValue(); }

	void Start() { Speed = std::max(0, Speed); Running = true; }
	void Stop() { Running = false; }

	void SetDirection(const CValue& direction) { Direction = direction.GetIntValue(); }
	void SetSpeed(const CValue& speed) { Speed = speed.GetIntValue(); }
	void SetDeceleration(const CValue& deceleration) { Deceleration = deceleration.GetIntValue(); }

	void SetXPosition(const CValue& x) { SetX(x); }
	void SetYPosition(const CValue& y) { SetY(y); }

	void BringToFront() { FixedValue = 0; }
	void MakeInvisible() { Visible = false; }
	void Reappear() { Visible = true; }

	CValue GetNumLines() const;

	int FontHandle = 0;
	int Width = 0;
	int Height = 0;

private:
	std::string Text;

	int InkEffect = 0;
	int SemiTransparency = 0;
	int Direction = 0;
	int Speed = 0;
	int Deceleration = 0;
	bool Running = false;
};
