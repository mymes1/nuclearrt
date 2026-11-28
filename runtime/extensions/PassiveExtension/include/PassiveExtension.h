#pragma once

#include <string>

#include "Extension.h"

/// <summary>
/// Base for extensions whose objects are present in a game but never driven by
/// events. Creating the correct runtime type keeps object counts, selection and
/// collision bounds working; there are no actions, conditions or expressions to
/// translate because the game never uses any.
/// </summary>
class PassiveExtension : public Extension {
public:
	PassiveExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}
};
