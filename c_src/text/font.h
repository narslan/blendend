#pragma once
#include "../nif/nif_resource.h"
#include <blend2d/blend2d.h>
#include <erl_nif.h>
#include <mutex>

struct FontFace {
	BLFontFace value;
	BLFontData data;
	ErlNifEnv* bin_env = nullptr;
	ERL_NIF_TERM bin_term = 0;

	std::once_flag coverage_once;
	BLCoverageSet cmap_coverage;
	BLResult coverage_result = BL_SUCCESS;

	void destroy() noexcept
	{
		cmap_coverage.reset();
		value.reset();
		data.reset();
		if(bin_env) {
			enif_free_env(bin_env);
			bin_env = nullptr;
		}
	}
};

struct Font {
	BLFont value;
	FontFace* owner = nullptr; // keep face alive while font lives

	void destroy()
	{
		if(owner) {
			NifResource<FontFace>::release(owner);
			owner = nullptr;
		}
		value.reset();
	}
};
