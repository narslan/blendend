#pragma once
#include "../nif/nif_resource.h"
#include "../nif/nif_util.h"
#include "erl_nif.h"

#include <blend2d/blend2d.h>
#include <string>
#include <unordered_map>
struct Color {
	BLRgba32 value;

	void destroy() noexcept
	{
		// Nothing to do; BLRgba32 has no dynamic resources.
	}
};

struct Gradient {
	BLGradient value;

	void destroy() noexcept
	{
		value.reset();
	}
};

struct Pattern {
	BLPattern value;

	void destroy() noexcept
	{
		value.reset();
	}
};

struct Style {
	// --- Fill ---
	Color* color = nullptr;
	Gradient* gradient = nullptr;
	Pattern* pattern = nullptr;
	bool has_comp_op = false;
	// --- Stroke ---
	Color* stroke_color = nullptr;
	Gradient* stroke_gradient = nullptr;
	Pattern* stroke_pattern = nullptr;
	double stroke_alpha = 1.0;
	bool stroke_alpha_set = false;

	BLStrokeOptions stroke_opts;
	bool has_stroke_opts = false;

	// --- Common ---
	double alpha = 1.0;
	BLCompOp comp_op = BL_COMP_OP_SRC_OVER;

	Style() noexcept
	{
		stroke_opts.set_width(1.0f);
		stroke_opts.set_miter_limit(4.0f);
		stroke_opts.set_start_cap(BL_STROKE_CAP_BUTT);
		stroke_opts.set_end_cap(BL_STROKE_CAP_BUTT);
		stroke_opts.set_join(BL_STROKE_JOIN_MITER_CLIP);
	}

	bool has_fill() const noexcept
	{
		return pattern || gradient || color;
	}

	bool has_stroke() const noexcept
	{
		// “there is stroke info here” if we either explicitly set
		// some stroke options or we set a stroke style (color/gradient).
		if(stroke_color || stroke_gradient || stroke_pattern)
			return true;
		if(has_stroke_opts)
			return true;
		return false;
	}

	// --- Apply Fill ---
	void apply_fill(BLContext* ctx) const noexcept
	{
		// precedence: pattern > gradient > color
		if(pattern) {
			ctx->set_fill_style(pattern->value);
		}
		else if(gradient) {
			ctx->set_fill_style(gradient->value);
		}
		else if(color) {
			ctx->set_fill_style(color->value);
		}
	}

	// --- Apply Stroke ---
	void apply_stroke(BLContext* ctx) const noexcept
	{
		if(has_stroke_opts)
			ctx->set_stroke_options(stroke_opts);

		if(stroke_alpha_set)
			ctx->set_stroke_alpha(stroke_alpha);

		if(stroke_pattern)
			ctx->set_stroke_style(stroke_pattern->value);
		if(stroke_color)
			ctx->set_stroke_style(stroke_color->value);
		else if(stroke_gradient)
			ctx->set_stroke_style(stroke_gradient->value);
	}

	void apply(BLContext* ctx) const noexcept
	{
		if(has_comp_op)
			ctx->set_comp_op(comp_op);
		if(alpha != 1.0)
			ctx->set_global_alpha(alpha);

		if(has_fill())
			apply_fill(ctx);
		if(has_stroke())
			apply_stroke(ctx);
	}
};

inline bool parse_comp_op(ErlNifEnv* env, ERL_NIF_TERM term, BLCompOp* out)
{
	char op[32];
	if(!enif_get_atom(env, term, op, sizeof(op), ERL_NIF_UTF8))
		return false;

	static const std::unordered_map<std::string, BLCompOp> comp_map = {
	    {"src_over", BL_COMP_OP_SRC_OVER},
	    {"src_copy", BL_COMP_OP_SRC_COPY},
	    {"src_in", BL_COMP_OP_SRC_IN},
	    {"src_out", BL_COMP_OP_SRC_OUT},
	    {"src_atop", BL_COMP_OP_SRC_ATOP},
	    {"dst_over", BL_COMP_OP_DST_OVER},
	    {"dst_copy", BL_COMP_OP_DST_COPY},
	    {"dst_in", BL_COMP_OP_DST_IN},
	    {"dst_out", BL_COMP_OP_DST_OUT},
	    {"dst_atop", BL_COMP_OP_DST_ATOP},
	    {"difference", BL_COMP_OP_DIFFERENCE},
	    {"multiply", BL_COMP_OP_MULTIPLY},
	    {"screen", BL_COMP_OP_SCREEN},
	    {"overlay", BL_COMP_OP_OVERLAY},
	    {"xor", BL_COMP_OP_XOR},
	    {"clear", BL_COMP_OP_CLEAR},
	    {"plus", BL_COMP_OP_PLUS},
	    {"minus", BL_COMP_OP_MINUS},
	    {"modulate", BL_COMP_OP_MODULATE},
	    {"darken", BL_COMP_OP_DARKEN},
	    {"lighten", BL_COMP_OP_LIGHTEN},
	    {"color_dodge", BL_COMP_OP_COLOR_DODGE},
	    {"color_burn", BL_COMP_OP_COLOR_BURN},
	    {"linear_burn", BL_COMP_OP_LINEAR_BURN},
	    {"pin_light", BL_COMP_OP_PIN_LIGHT},
	    {"hard_light", BL_COMP_OP_HARD_LIGHT},
	    {"soft_light", BL_COMP_OP_SOFT_LIGHT},
	    {"exclusion", BL_COMP_OP_EXCLUSION}};

	auto it = comp_map.find(std::string(op));
	if(it == comp_map.end())
		return false;

	*out = it->second;
	return true;
}

inline bool
parse_style(ErlNifEnv* env, const ERL_NIF_TERM argv[], int argc, int opts_index, Style* out)
{

	if(argc <= opts_index)
		return true;

	ERL_NIF_TERM list = argv[opts_index], head, tail;
	if(!enif_is_list(env, list))
		return false;

	bool stroke_seen = false;
	bool alpha_seen = false;
	double alpha_value = 1.0;
	bool ok = true;

	// Helper for stroke_opts fields: parses value, applies setter, and marks stroke flags
	auto set_stroke_opt = [&]<typename T>(ERL_NIF_TERM term, auto parser, auto setter) {
		if(set_opt<T>(env, term, parser, setter)) {
			out->has_stroke_opts = true;
			stroke_seen = true;
		}
		else {
			ok = false;
		}
	};

	while(enif_get_list_cell(env, list, &head, &tail)) {
		const ERL_NIF_TERM* tup;
		int arity;
		char key_buf[64];

		if(!enif_get_tuple(env, head, &arity, &tup) || arity != 2 ||
		   !enif_get_atom(env, tup[0], key_buf, sizeof(key_buf), ERL_NIF_UTF8)) {
			ok = false;
			list = tail;
			continue;
		}

		std::string_view key(key_buf);
		ERL_NIF_TERM val = tup[1];

		// --- Fill (accepts color / gradient / pattern) ---
		if(key == "fill") {
			if(auto c = NifResource<Color>::get(env, val))
				out->color = c;
			else if(auto g = NifResource<Gradient>::get(env, val))
				out->gradient = g;
			else if(auto p = NifResource<Pattern>::get(env, val))
				out->pattern = p;
			else
				ok = false;
		}

		// --- Stroke (accepts color / gradient / pattern) ---
		else if(key == "stroke") {
			if(auto c = NifResource<Color>::get(env, val)) {
				out->stroke_color = c;
				stroke_seen = true;
			}
			else if(auto g = NifResource<Gradient>::get(env, val)) {
				out->stroke_gradient = g;
				stroke_seen = true;
			}
			else if(auto p = NifResource<Pattern>::get(env, val)) {
				out->stroke_pattern = p;
				stroke_seen = true;
			}
			else {
				ok = false;
			}
		}
		else if(key == "stroke_alpha") {
			if(enif_get_double(env, val, &out->stroke_alpha)) {
				out->stroke_alpha_set = true;
				stroke_seen = true;
			}
			else {
				ok = false;
			}
		}

		// --- Stroke Options (BLStrokeOptions BLObject setters) ---
		else if(key == "stroke_width" || key == "width") {
			set_stroke_opt.template operator()<float>(
			    val, get_float, [&](float v) { out->stroke_opts.set_width(v); });
		}
		else if(key == "stroke_miter_limit" || key == "miter_limit") {
			set_stroke_opt.template operator()<float>(
			    val, get_float, [&](float v) { out->stroke_opts.set_miter_limit(v); });
		}
		else if(key == "stroke_cap" || key == "cap") {
			set_stroke_opt.template operator()<BLStrokeCap>(val, parse_cap, [&](BLStrokeCap v) {
				out->stroke_opts.set_start_cap(v);
				out->stroke_opts.set_end_cap(v);
			});
		}
		else if(key == "start_cap") {
			set_stroke_opt.template operator()<BLStrokeCap>(
			    val, parse_cap, [&](BLStrokeCap v) { out->stroke_opts.set_start_cap(v); });
		}
		else if(key == "end_cap") {
			set_stroke_opt.template operator()<BLStrokeCap>(
			    val, parse_cap, [&](BLStrokeCap v) { out->stroke_opts.set_end_cap(v); });
		}
		else if(key == "stroke_join" || key == "join") {
			set_stroke_opt.template operator()<BLStrokeJoin>(
			    val, parse_join, [&](BLStrokeJoin v) { out->stroke_opts.set_join(v); });
		}
		else if(key == "stroke_dash_offset" || key == "dash_offset") {
			set_stroke_opt.template operator()<float>(
			    val, get_float, [&](float v) { out->stroke_opts.set_dash_offset(v); });
		}
		else if(key == "stroke_dash_array" || key == "dash_array") {
			std::vector<float> dashes;
			if(parse_dash_array(env, val, &dashes) &&
			   out->stroke_opts.set_dash_array(dashes.data(), dashes.size()) == BL_SUCCESS) {
				out->has_stroke_opts = true;
				stroke_seen = true;
			}
			else {
				ok = false;
			}
		}

		// --- General ---
		else if(key == "alpha") {
			if(enif_get_double(env, tup[1], &alpha_value))
				alpha_seen = true;
			else
				ok = false;
		}
		else if(key == "comp_op") {
			if(parse_comp_op(env, tup[1], &out->comp_op)) {
				out->has_comp_op = true;
			}
			else {
				ok = false;
			}
		}

		// Unknown key
		list = tail;
	}

	// Apply deferred `alpha` once we know whether stroke styling was provided.
	if(alpha_seen) {
		if(stroke_seen && !out->stroke_alpha_set) {
			out->stroke_alpha = alpha_value;
			out->stroke_alpha_set = true;
		}
		else if(!stroke_seen) {
			out->alpha = alpha_value;
		}
	}

	return ok;
}
