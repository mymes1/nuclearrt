#pragma once

#include <string>

#include "PassiveExtension.h"

// MooClick: the online multiplayer object. Present in one frame but never
// used by any event, so the object only has to exist.
class MooClickExtension : public PassiveExtension {
public:
	MooClickExtension(unsigned int objectInfoHandle, int type, std::string name)
		: PassiveExtension(objectInfoHandle, type, name) {}
};
