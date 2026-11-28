#pragma once

#include <string>

#include "PassiveExtension.h"

// String Parser: splits strings into tokens. Present in one frame but never
// used by any event, so the object only has to exist.
class StringParserExtension : public PassiveExtension {
public:
	StringParserExtension(unsigned int objectInfoHandle, int type, std::string name)
		: PassiveExtension(objectInfoHandle, type, name) {}
};
