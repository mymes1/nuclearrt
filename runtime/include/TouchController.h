#pragma once

#include <cstdint>
#include <vector>

struct SDL_Window;
struct SDL_TouchFingerEvent;

/** A single on-screen control, either a direction of the D-pad or an action button. */
struct TouchControlCircle
{
	enum class Kind
	{
		DPadUp,
		DPadDown,
		DPadLeft,
		DPadRight,
		ButtonA,
		ButtonB,
		ButtonX,
		ButtonY
	};

	Kind kind;
	float centerX; // pixels, surface space
	float centerY;
	float radius;  // pixels
	bool pressed;
};

/**
 * On-screen touch controls for platforms without a keyboard, i.e. Android.
 *
 * Clickteam games almost always use the keyboard (or a gamepad) for movement, so
 * a straight port to a phone would be unplayable. This builds a small virtual
 * gamepad out of SDL touch events:
 *
 *  - a 4 way D-pad in the lower left of the screen,
 *  - four action buttons (A/B/X/Y style) in the lower right.
 *
 * Every contact is tracked separately, the pads only own the fingers that
 * started on them, and the state is OR'ed into the keyboard buffer (player one's
 * cursor keys and control keys) so both Fusion's "key is down" events and
 * movement extensions see the input without any changes to the game.
 */
class TouchController
{
public:
	static TouchController& Instance()
	{
		static TouchController instance;
		return instance;
	}

	void Initialize(SDL_Window* window);
	void Deinitialize();

	/** Handles one SDL finger event. Returns true when the touch belongs to an on-screen control. */
	bool HandleFingerEvent(const SDL_TouchFingerEvent& event);

	/** True when no finger is on an on-screen control. */
	bool IsTouchFree() const;

	/** True when the reported mouse state should be zeroed because the fingers are on a control. */
	bool ShouldSuppressMouse() const;

	/** Keyboard-style state, indexed with SDL scancodes (what SDL3InputBackend produces). */
	void ApplyKeyboardOverride(uint8_t* scancodes) const;

	/** Gamepad-style state, 8 bits per player, matching Input::m_gamepadState. */
	uint8_t GetGamepadState(int player) const;

	/** Layout of every on-screen control for the given surface size, in pixels. */
	std::vector<TouchControlCircle> GetControls(int surfaceWidth, int surfaceHeight) const;

	bool IsEnabled() const { return enabled; }
	void SetEnabled(bool value) { enabled = value; }

private:
	TouchController() = default;
	~TouchController() = default;
	TouchController(const TouchController&) = delete;
	TouchController& operator=(const TouchController&) = delete;

	struct Finger
	{
		int64_t id = -1;
		TouchControlCircle::Kind kind = TouchControlCircle::Kind::DPadUp;
		bool onControl = false;
	};

	void RefreshSurfaceSize() const;
	int64_t HitTest(float x, float y) const;
	bool IsPressed(TouchControlCircle::Kind kind) const;
	uint32_t DPadDown() const;

	bool enabled = true;
	SDL_Window* window = nullptr;
	mutable int surfaceWidth = 0;
	mutable int surfaceHeight = 0;

	std::vector<Finger> fingers;
};
