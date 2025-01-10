#include "Vector3.h"
#include "ColorRGB.h"

namespace dae
{
	ColorRGB::operator Vector3() const
	{
		return Vector3{ r, g, b };
	}
}