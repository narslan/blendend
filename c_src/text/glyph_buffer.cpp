#include "glyph_buffer.h"
#include "../nif/nif_resource.h"
#include "../nif/nif_util.h"

#include "erl_nif.h"
#include <blend2d/blend2d.h>

ERL_NIF_TERM glyph_buffer_new(ErlNifEnv* env,
                              [[maybe_unused]] int argc,
                              [[maybe_unused]] const ERL_NIF_TERM argv[])
{
  auto res = NifResource<GlyphBuffer>::alloc();
  return make_result_ok(env, NifResource<GlyphBuffer>::make(env, res));
}

ERL_NIF_TERM glyph_buffer_set_utf8_text(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
  if(argc != 2) {
    return enif_make_badarg(env);
  }

  auto gb = NifResource<GlyphBuffer>::get(env, argv[0]);
  if(gb == nullptr) {
    return enif_make_badarg(env);
  }

  ErlNifBinary bin;
  if(!enif_inspect_binary(env, argv[1], &bin)) {
    return enif_make_badarg(env);
  }

  const char* text = reinterpret_cast<const char*>(bin.data);
  gb->value.set_utf8_text(text, bin.size);
  return enif_make_atom(env, "ok");
}

