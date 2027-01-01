#pragma once

#include <erl_nif.h>

ERL_NIF_TERM runtime_build_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]);
ERL_NIF_TERM runtime_system_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]);
ERL_NIF_TERM runtime_resource_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]);
