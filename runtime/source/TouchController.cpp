#include "TouchController.h"

#include <algorithm>
#include <cmath>

#if defined(PLATFORM_ANDROID) && defined(NUCLEAR_BACKEND_SDL3)
#include <SDL3/SDL.h>
#endif

#if defined(PLATFORM_ANDROID) && defined(NUCLEAR_BACKEND_SDL3)

using Kind = TouchControlCircle::Kind;

namespace
{
	// The controls are sized in fractions of the shortest surface edge so they
	// look the same on every phone and tablet, in both orientations.
	constexpr float kDPadDistance = 0.115f;  // centre of the pad -> centre of an arrow
	constexpr float kDPadRadius = 0.062f;
	constexpr float kDPadMargin = 0.24f;     // distance from the screen edges

	constexpr float kButtonDistance = 0.115f;
	constexpr float kButtonRadius = 0.055f;
	constexpr float kButtonMargin = 0.20f;

	// visual opacity of the on-screen controls
	constexpr float kAlpha = 0.55f;
}

void TouchController::Initialize(SDL_Window* newWindow)
{
	this->window = newWindow;
	surfaceWidth = 0;
	surfaceHeight = 0;
	RefreshSurfaceSize();

	enabled = true;
	fingers.clear();
	fingers.reserve(10);
}

void TouchController::RefreshSurfaceSize() const
{
	if (window == nullptr)
	{
		return;
	}

	// Android surfaces change size on rotation and when the window/insets
	// change, so the size is read back before every layout/hit test.
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	if (width > 0 && height > 0)
	{
		surfaceWidth = width;
		surfaceHeight = height;
	}
}

void TouchController::Deinitialize()
{
	fingers.clear();
	enabled = false;
	window = nullptr;
}

bool TouchController::IsTouchFree() const
{
	for (const Finger& finger : fingers)
	{
		if (finger.onControl)
		{
			return false;
		}
	}
	return true;
}

bool TouchController::ShouldSuppressMouse() const
{
	return !IsTouchFree();
}

std::vector<TouchControlCircle> TouchController::GetControls(int width, int height) const
{
	std::vector<TouchControlCircle> controls;
	if (width <= 0 || height <= 0)
	{
		return controls;
	}

	const float scale = static_cast<float>(std::min(width, height));

	const float dpadX = kDPadMargin * scale;
	const float dpadY = static_cast<float>(height) - kDPadMargin * scale;
	const float dpadDistance = kDPadDistance * scale;
	const float dpadRadius = kDPadRadius * scale;

	const float buttonX = static_cast<float>(width) - kButtonMargin * scale;
	const float buttonY = static_cast<float>(height) - kButtonMargin * scale;
	const float buttonDistance = kButtonDistance * scale;
	const float buttonRadius = kButtonRadius * scale;

	const struct
	{
		Kind kind;
		float x;
		float y;
		float radius;
	} layout[] = {
		{ Kind::DPadUp, dpadX, dpadY - dpadDistance, dpadRadius },
		{ Kind::DPadDown, dpadX, dpadY + dpadDistance, dpadRadius },
		{ Kind::DPadLeft, dpadX - dpadDistance, dpadY, dpadRadius },
		{ Kind::DPadRight, dpadX + dpadDistance, dpadY, dpadRadius },

		{ Kind::ButtonY, buttonX, buttonY - buttonDistance, buttonRadius },
		{ Kind::ButtonA, buttonX, buttonY + buttonDistance, buttonRadius },
		{ Kind::ButtonX, buttonX - buttonDistance, buttonY, buttonRadius },
		{ Kind::ButtonB, buttonX + buttonDistance, buttonY, buttonRadius },
	};

	for (const auto& control : layout)
	{
		TouchControlCircle circle;
		circle.kind = control.kind;
		circle.centerX = control.x;
		circle.centerY = control.y;
		circle.radius = control.radius;
		circle.pressed = IsPressed(control.kind);
		controls.push_back(circle);
	}

	return controls;
}

int64_t TouchController::HitTest(float x, float y) const
{
	RefreshSurfaceSize();

	// SDL reports finger positions normalized to the window, while the control
	// layout is in surface pixels.
	const float pixelX = x * static_cast<float>(surfaceWidth);
	const float pixelY = y * static_cast<float>(surfaceHeight);

	const std::vector<TouchControlCircle> controls = GetControls(surfaceWidth, surfaceHeight);
	for (const TouchControlCircle& control : controls)
	{
		// slightly larger than the visual circle so the controls are forgiving
		const float radius = control.radius * 1.25f;
		const float dx = pixelX - control.centerX;
		const float dy = pixelY - control.centerY;
		if (dx * dx + dy * dy <= radius * radius)
		{
			return static_cast<int64_t>(control.kind);
		}
	}

	return -1;
}

bool TouchController::IsPressed(Kind kind) const
{
	for (const Finger& finger : fingers)
	{
		if (finger.onControl && finger.kind == kind)
		{
			return true;
		}
	}
	return false;
}

uint32_t TouchController::DPadDown() const
{
	uint32_t down = 0;
	if (IsPressed(Kind::DPadUp)) down |= 1u << 0;
	if (IsPressed(Kind::DPadDown)) down |= 1u << 1;
	if (IsPressed(Kind::DPadLeft)) down |= 1u << 2;
	if (IsPressed(Kind::DPadRight)) down |= 1u << 3;
	return down;
}

bool TouchController::HandleFingerEvent(const SDL_TouchFingerEvent& event)
{
	if (!enabled)
	{
		return false;
	}

	switch (event.type)
	{
		case SDL_EVENT_FINGER_DOWN:
		{
			const int64_t hit = HitTest(event.x, event.y);
			if (hit < 0)
			{
				return false;
			}

			Finger finger;
			finger.id = event.fingerID;
			finger.kind = static_cast<Kind>(hit);
			finger.onControl = true;
			fingers.push_back(finger);
			return true;
		}
		case SDL_EVENT_FINGER_MOTION:
		{
			for (Finger& finger : fingers)
			{
				if (finger.id != event.fingerID)
				{
					continue;
				}

				// sliding from one control to the next keeps the same finger
				const int64_t hit = HitTest(event.x, event.y);
				if (hit < 0)
				{
					finger.onControl = false;
				}
				else
				{
					finger.onControl = true;
					finger.kind = static_cast<Kind>(hit);
				}
				return true;
			}
			return false;
		}
		case SDL_EVENT_FINGER_UP:
		case SDL_EVENT_FINGER_CANCELED:
		{
			auto it = std::find_if(fingers.begin(), fingers.end(), [&](const Finger& finger)
			{
				return finger.id == event.fingerID;
			});

			if (it == fingers.end())
			{
				return false;
			}

			fingers.erase(it);
			return true;
		}
	}

	return false;
}

void TouchController::ApplyKeyboardOverride(uint8_t* scancodes) const
{
	if (!enabled || scancodes == nullptr)
	{
		return;
	}

	// Player one's default controls in Fusion: cursor keys for the four
	// direction bits, space / control / shift / enter for buttons 1-4.
	const uint32_t down = DPadDown();
	if (down & (1u << 0))
		scancodes[SDL_SCANCODE_UP] = 1;
	if (down & (1u << 1))
		scancodes[SDL_SCANCODE_DOWN] = 1;
	if (down & (1u << 2))
		scancodes[SDL_SCANCODE_LEFT] = 1;
	if (down & (1u << 3))
		scancodes[SDL_SCANCODE_RIGHT] = 1;

	if (IsPressed(Kind::ButtonA))
		scancodes[SDL_SCANCODE_SPACE] = 1;
	if (IsPressed(Kind::ButtonB))
		scancodes[SDL_SCANCODE_LCTRL] = 1;
	if (IsPressed(Kind::ButtonX))
		scancodes[SDL_SCANCODE_LSHIFT] = 1;
	if (IsPressed(Kind::ButtonY))
		scancodes[SDL_SCANCODE_RETURN] = 1;
}

uint8_t TouchController::GetGamepadState(int player) const
{
	// players 2-4 have no touch controls, player one gets the virtual pad
	if (!enabled || player != 0)
	{
		return 0;
	}

	// layout matches SDL3InputBackend::GetGamepadButtonState:
	// 0 up, 1 down, 2 left, 3 right, 4 A/south, 5 B/east, 6 X/west, 7 Y/north
	uint8_t state = 0;
	const uint32_t down = DPadDown();
	if (down & (1u << 0))
		state |= 1 << 0;
	if (down & (1u << 1))
		state |= 1 << 1;
	if (down & (1u << 2))
		state |= 1 << 2;
	if (down & (1u << 3))
		state |= 1 << 3;

	if (IsPressed(Kind::ButtonA))
		state |= 1 << 4;
	if (IsPressed(Kind::ButtonB))
		state |= 1 << 5;
	if (IsPressed(Kind::ButtonX))
		state |= 1 << 6;
	if (IsPressed(Kind::ButtonY))
		state |= 1 << 7;

	return state;
}

#else

// Every other platform uses a mouse/keyboard/gamepad, so the touch controller
// is compiled out and stays a no-op.
void TouchController::Initialize(SDL_Window*) {}
void TouchController::Deinitialize() {}
bool TouchController::HandleFingerEvent(const SDL_TouchFingerEvent&) { return false; }
bool TouchController::IsTouchFree() const { return true; }
bool TouchController::ShouldSuppressMouse() const { return false; }
void TouchController::ApplyKeyboardOverride(uint8_t*) const {}
uint8_t TouchController::GetGamepadState(int) const { return 0; }
std::vector<TouchControlCircle> TouchController::GetControls(int, int) const { return {}; }
int64_t TouchController::HitTest(float, float) const { return -1; }
bool TouchController::IsPressed(TouchControlCircle::Kind) const { return false; }
uint32_t TouchController::DPadDown() const { return 0; }

#endif
