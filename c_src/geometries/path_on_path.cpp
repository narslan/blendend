#include "path_on_path.h"
#include "path.h"
#include "../nif/nif_resource.h"
#include "../nif/nif_util.h"

#include <blend2d/blend2d.h>
#include <array>
#include <cstring>
#include <string_view>

namespace {

bool parse_approx_options(ErlNifEnv* env, ERL_NIF_TERM opts_term, BLApproximationOptions* out, bool* has_opts)
{
  *out = bl_default_approximation_options;
  *has_opts = false;

  if(!enif_is_list(env, opts_term))
    return false;

  unsigned len = 0;
  if(!enif_get_list_length(env, opts_term, &len) || len == 0)
    return true;

  ERL_NIF_TERM list = opts_term, head, tail;
  while(enif_get_list_cell(env, list, &head, &tail)) {
    int arity = 0;
    const ERL_NIF_TERM* tuple = nullptr;
    if(!enif_get_tuple(env, head, &arity, &tuple) || arity != 2)
      return false;

    char key_buf[32];
    if(!enif_get_atom(env, tuple[0], key_buf, sizeof(key_buf), ERL_NIF_UTF8))
      return false;

    std::string_view key(key_buf);
    double val = 0.0;
    ErlNifSInt64 ival = 0;

    if(enif_get_double(env, tuple[1], &val)) {
      // ok
    }
    else if(enif_get_int64(env, tuple[1], &ival)) {
      val = static_cast<double>(ival);
    }
    else {
      return false;
    }

    if(key == "tolerance" || key == "simplify_tolerance") {
      out->simplify_tolerance = val;
      *has_opts = true;
    }
    else if(key == "offset_parameter") {
      out->offset_parameter = val;
      *has_opts = true;
    }
    else {
      return false;
    }

    list = tail;
  }

  return true;
}

bool parse_flags(ErlNifEnv* env, ERL_NIF_TERM flags_term, BLPathOnPathFlags* out)
{
  *out = BL_PATH_ON_PATH_NO_FLAGS;

  if(!enif_is_list(env, flags_term))
    return false;

  static constexpr std::array<std::pair<std::string_view, BLPathOnPathFlags>, 2> kFlags = {{
      {"flat_corners", BL_PATH_ON_PATH_FLAT_CORNERS},
      {"clip_source", BL_PATH_ON_PATH_CLIP_SOURCE},
  }};

  ERL_NIF_TERM list = flags_term, head, tail;
  while(enif_get_list_cell(env, list, &head, &tail)) {
    BLPathOnPathFlags flag = BL_PATH_ON_PATH_NO_FLAGS;
    if(!parse_atom_enum(env, head, kFlags, &flag))
      return false;
    *out |= flag;
    list = tail;
  }

  return true;
}

bool parse_point(ErlNifEnv* env, ERL_NIF_TERM term, BLPoint* out)
{
  int arity = 0;
  const ERL_NIF_TERM* tuple = nullptr;
  if(!enif_get_tuple(env, term, &arity, &tuple) || arity != 2)
    return false;

  float x = 0.0f;
  float y = 0.0f;
  if(!get_float(env, tuple[0], &x) || !get_float(env, tuple[1], &y))
    return false;

  out->x = static_cast<double>(x);
  out->y = static_cast<double>(y);
  return true;
}

} // namespace

// path_on_path_new() -> {:ok, pop}
ERL_NIF_TERM path_on_path_new(ErlNifEnv* env, [[maybe_unused]] int argc, [[maybe_unused]] const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::alloc();
  if(!pop)
    return make_result_error(env, "path_on_path_alloc_failed");

  return make_result_ok(env, NifResource<PathOnPath>::make(env, pop));
}

// path_on_path_create(pop, spine_path, opts) -> :ok | {:error, reason}
ERL_NIF_TERM path_on_path_create(ErlNifEnv* env, [[maybe_unused]] int argc, const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::get(env, argv[0]);
  if(!pop)
    return make_result_error(env, "path_on_path_invalid_resource");

  auto spine = NifResource<Path>::get(env, argv[1]);
  if(!spine)
    return make_result_error(env, "path_on_path_invalid_spine");

  BLApproximationOptions approx_opts{};
  bool has_opts = false;
  if(!parse_approx_options(env, argv[2], &approx_opts, &has_opts))
    return make_result_error(env, "path_on_path_invalid_options");

  BLResult res = has_opts
      ? pop->value.create(spine->value, approx_opts)
      : pop->value.create(spine->value);

  if(res != BL_SUCCESS)
    return make_result_error(env, bl_result_as_string(res));

  return enif_make_atom(env, "ok");
}

// path_on_path_reset(pop) -> :ok
ERL_NIF_TERM path_on_path_reset(ErlNifEnv* env, [[maybe_unused]] int argc, const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::get(env, argv[0]);
  if(!pop)
    return make_result_error(env, "path_on_path_invalid_resource");

  BLResult res = pop->value.reset();
  if(res != BL_SUCCESS)
    return make_result_error(env, bl_result_as_string(res));

  return enif_make_atom(env, "ok");
}

// path_on_path_empty(pop) -> boolean()
ERL_NIF_TERM path_on_path_empty(ErlNifEnv* env, [[maybe_unused]] int argc, const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::get(env, argv[0]);
  if(!pop)
    return make_result_error(env, "path_on_path_invalid_resource");

  return enif_make_atom(env, pop->value.is_empty() ? "true" : "false");
}

// path_on_path_spine(pop) -> {:ok, path}
ERL_NIF_TERM path_on_path_spine(ErlNifEnv* env, [[maybe_unused]] int argc, const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::get(env, argv[0]);
  if(!pop)
    return make_result_error(env, "path_on_path_invalid_resource");

  auto out_path = NifResource<Path>::alloc();
  if(!out_path)
    return make_result_error(env, "path_alloc_failed");

  out_path->value = pop->value.spine();
  return make_result_ok(env, NifResource<Path>::make(env, out_path));
}

// path_on_path_apply(pop, dst_path, src_path, origin_tuple, flags_list) -> :ok | {:error, reason}
ERL_NIF_TERM path_on_path_apply(ErlNifEnv* env, [[maybe_unused]] int argc, const ERL_NIF_TERM argv[])
{
  auto pop = NifResource<PathOnPath>::get(env, argv[0]);
  if(!pop)
    return make_result_error(env, "path_on_path_invalid_resource");

  auto dst = NifResource<Path>::get(env, argv[1]);
  if(!dst)
    return make_result_error(env, "path_on_path_invalid_dst");

  auto src = NifResource<Path>::get(env, argv[2]);
  if(!src)
    return make_result_error(env, "path_on_path_invalid_src");

  BLPoint origin{0.0, 0.0};
  if(!parse_point(env, argv[3], &origin))
    return make_result_error(env, "path_on_path_invalid_origin");

  BLPathOnPathFlags flags = BL_PATH_ON_PATH_NO_FLAGS;
  if(!parse_flags(env, argv[4], &flags))
    return make_result_error(env, "path_on_path_invalid_flags");

  BLResult res = pop->value.apply(dst->value, src->value, origin, flags);
  if(res != BL_SUCCESS)
    return make_result_error(env, bl_result_as_string(res));

  return enif_make_atom(env, "ok");
}
