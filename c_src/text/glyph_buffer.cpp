#include "glyph_buffer.h"
#include "../nif/nif_resource.h"
#include "../nif/nif_util.h"

#include "erl_nif.h"
#include <blend2d/blend2d.h>

ERL_NIF_TERM glyph_buffer_new(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
  if(argc != 1) {
    return enif_make_badarg(env);
  }

  ErlNifBinary bin;
  if(!enif_inspect_binary(env, argv[0], &bin)) {
    return enif_make_badarg(env);
  }

  auto res = NifResource<GlyphBuffer>::alloc();
  if(res == nullptr) {
    return make_result_error(env, "alloc_failed");
  }

  const char* text = reinterpret_cast<const char*>(bin.data);
  BLResult result = res->value.set_utf8_text(text, bin.size);
  if(result != BL_SUCCESS) {
    enif_release_resource(res);
    return make_result_error(env, "set_utf8_text_failed");
  }

  return make_result_ok(env, NifResource<GlyphBuffer>::make(env, res));
}
