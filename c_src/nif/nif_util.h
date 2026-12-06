#pragma once
#include <blend2d/blend2d.h>
#include <erl_nif.h>
#include <functional>
#include <initializer_list>
#include <string_view>
#include <type_traits>
#include <utility>

template <typename Enum, size_t N>
static bool parse_atom_enum(ErlNifEnv* env,
                            ERL_NIF_TERM term,
                            const std::array<std::pair<std::string_view, Enum>, N>& table,
                            Enum* out)
{
	char buf[32];
	if(!enif_get_atom(env, term, buf, sizeof(buf), ERL_NIF_UTF8))
		return false;

	std::string_view key(buf);
	for(const auto& [name, val] : table) {
		if(name == key) {
			*out = val;
			return true;
		}
	}
	return false;
}
static bool parse_cap(ErlNifEnv* env, ERL_NIF_TERM term, BLStrokeCap* out)
{
	static constexpr std::array<std::pair<std::string_view, BLStrokeCap>, 6> kCaps = {{
	    {"butt", BL_STROKE_CAP_BUTT},
	    {"round", BL_STROKE_CAP_ROUND},
	    {"square", BL_STROKE_CAP_SQUARE},
	    {"round_rev", BL_STROKE_CAP_ROUND_REV},
	    {"triangle", BL_STROKE_CAP_TRIANGLE},
	    {"triangle_rev", BL_STROKE_CAP_TRIANGLE_REV},
	}};
	return parse_atom_enum(env, term, kCaps, out);
}

static bool parse_join(ErlNifEnv* env, ERL_NIF_TERM term, BLStrokeJoin* out)
{
	static constexpr std::array<std::pair<std::string_view, BLStrokeJoin>, 5> kJoins = {{
	    {"miter_clip", BL_STROKE_JOIN_MITER_CLIP},
	    {"miter_bevel", BL_STROKE_JOIN_MITER_BEVEL},
	    {"miter_round", BL_STROKE_JOIN_MITER_ROUND},
	    {"bevel", BL_STROKE_JOIN_BEVEL},
	    {"round", BL_STROKE_JOIN_ROUND},
	}};
	return parse_atom_enum(env, term, kJoins, out);
}

static bool parse_comp_op(ErlNifEnv* env, ERL_NIF_TERM term, BLCompOp* out)
{
	static constexpr std::array<std::pair<std::string_view, BLCompOp>, 28> kCompOps = {{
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
	    {"exclusion", BL_COMP_OP_EXCLUSION},
	}};
	return parse_atom_enum(env, term, kCompOps, out);
}

// Parses a value using `parser` and calls `setter(val)` only if parsing succeeds
template <typename T, typename Parser, typename Setter>
bool set_opt(ErlNifEnv* env, ERL_NIF_TERM term, Parser parser, Setter setter)
{
	T val;
	if(!parser(env, term, &val))
		return false;
	setter(val);
	return true;
}

// Reads a double (or int64) from Erlang and converts to float
inline bool get_float(ErlNifEnv* env, ERL_NIF_TERM term, float* out)
{
	double d;
	if(enif_get_double(env, term, &d)) {
		*out = static_cast<float>(d);
		return true;
	}
	ErlNifSInt64 i;
	if(enif_get_int64(env, term, &i)) {
		*out = static_cast<float>(i);
		return true;
	}
	return false;
}

inline ERL_NIF_TERM make_result_ok(ErlNifEnv* env, ERL_NIF_TERM term)
{
	return enif_make_tuple2(env, enif_make_atom(env, "ok"), term);
}

// Helper: {:error, "reason"}
inline ERL_NIF_TERM make_result_error(ErlNifEnv* env, const char* reason)
{
	return enif_make_tuple2(env, enif_make_atom(env, "error"), enif_make_atom(env, reason));
}

inline ERL_NIF_TERM make_binary_from_str(ErlNifEnv* env, const char* str)
{
	ErlNifBinary bin;
	size_t len = strlen(str);
	enif_alloc_binary(len, &bin);
	memcpy(bin.data, str, len);
	return enif_make_binary(env, &bin);
}

template <typename T>
ERL_NIF_TERM map_from_fields(
    ErlNifEnv* env,
    const T& obj,
    std::initializer_list<std::pair<const char*, std::function<double(const T&)>>> fields)
{
	ERL_NIF_TERM map = enif_make_new_map(env);

	for(auto& f : fields) {
		const char* name = f.first;
		const auto& accessor = f.second; // std::function<double(const T&)>
		double val = accessor(obj);
		ERL_NIF_TERM key = make_binary_from_str(env, name);
		ERL_NIF_TERM erl_val = enif_make_double(env, val);
		enif_make_map_put(env, map, key, erl_val, &map);
	}

	return map;
}

template <typename T>
static void map_put_number(ErlNifEnv* env, ERL_NIF_TERM& map, const char* key, T value)
{
	ERL_NIF_TERM k = make_binary_from_str(env, key);

	if constexpr(std::is_integral_v<T>) {
		enif_make_map_put(env, map, k, enif_make_int(env, static_cast<int>(value)), &map);
	}
	else if constexpr(std::is_floating_point_v<T>) {
		enif_make_map_put(env, map, k, enif_make_double(env, static_cast<double>(value)), &map);
	}
}

template <typename PointT>
static ERL_NIF_TERM point_to_map_impl(ErlNifEnv* env, const PointT* p)
{
	ERL_NIF_TERM map = enif_make_new_map(env);
	map_put_number(env, map, "x", p->value->x);
	map_put_number(env, map, "y", p->value->y);
	return map;
}

// Small macro helpers
#define PUT_STR(env, map, key, val) \
	enif_make_map_put(env, map, make_binary_from_str(env, key), val, &(map))

#define PUT_NUM(env, map, key, val) map_put_number(env, map, key, val)
