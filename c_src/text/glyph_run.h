// glyph_run.h
#pragma once

#include "../nif/nif_resource.h"
#include "glyph_buffer.h"
#include <blend2d/blend2d.h>
#include <erl_nif.h>

// glyph_run.h
struct GlyphRun {
	BLGlyphRun run{};
	GlyphBuffer* owner = nullptr;

	void destroy() noexcept
	{
		if(owner) {
			NifResource<GlyphBuffer>::release(owner);
			owner = nullptr;
		}
	}
};
