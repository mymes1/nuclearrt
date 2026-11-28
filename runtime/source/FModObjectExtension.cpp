#include "FModObjectExtension.h"
#include "Application.h"

#include <cmath>

void FModObjectExtension::Initialize()
{
	// NaN
}	

CValue FModObjectExtension::FloatModulus(CValue a, CValue b)
{
	return CValue(std::fmod(a.GetDoubleValue(), b.GetDoubleValue()));
}
