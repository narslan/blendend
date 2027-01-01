#pragma once

#include <blend2d/blend2d.h>
#include <erl_nif.h>

struct PathOnPath {
	BLPathOnPath value;

	void destroy()
	{
		value.reset();
	}
};

