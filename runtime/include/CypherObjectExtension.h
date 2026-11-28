#pragma once

#include <string>

#include "PassiveExtension.h"

// Cypher: a string encryption object. The game places it in a few frames but
// never issues actions on it, so it only has to exist as an object.
class CypherObjectExtension : public PassiveExtension {
public:
	CypherObjectExtension(unsigned int objectInfoHandle, int type, std::string name)
		: PassiveExtension(objectInfoHandle, type, name) {}
};
