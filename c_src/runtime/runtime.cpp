#include "../nif/nif_util.h"

#include <array>
#include <blend2d/blend2d.h>
#include <cstring>
#include <string_view>

constexpr std::string_view build_type_to_str(uint32_t build_type) noexcept
{
	switch(build_type) {
	case BL_RUNTIME_BUILD_TYPE_DEBUG:
		return "debug";
	case BL_RUNTIME_BUILD_TYPE_RELEASE:
		return "release";
	default:
		return "unknown";
	}
}

ERL_NIF_TERM decode_cpu_features(ErlNifEnv* env, uint32_t features, uint32_t arch)
{
	struct FeatureFlag {
		uint32_t mask;
		const char* name;
	};

	static constexpr std::array<FeatureFlag, 9> x86_flags{
	    {{.mask = BL_RUNTIME_CPU_FEATURE_X86_SSE2, .name = "sse2"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_SSE3, .name = "sse3"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_SSSE3, .name = "ssse3"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_SSE4_1, .name = "sse4_1"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_SSE4_2, .name = "sse4_2"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_AVX, .name = "avx"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_AVX2, .name = "avx2"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_AVX512, .name = "avx512"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_X86_AVX512_V2, .name = "avx512_v2"}}};

	static constexpr std::array<FeatureFlag, 3> arm_flags{
	    {{.mask = BL_RUNTIME_CPU_FEATURE_ARM_ASIMD, .name = "asimd"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_ARM_CRC32, .name = "crc32"},
	     {.mask = BL_RUNTIME_CPU_FEATURE_ARM_PMULL, .name = "pmull"}}};

	ERL_NIF_TERM list = enif_make_list(env, 0);

	auto append_matching = [&](const auto& flag_table) {
		// Iterate in reverse so enif_make_list_cell preserves ascending order
		for(auto it = flag_table.rbegin(); it != flag_table.rend(); ++it) {
			if((features & it->mask) != 0) {
				list = enif_make_list_cell(env, enif_make_atom(env, it->name), list);
			}
		}
	};

	if(arch == BL_RUNTIME_CPU_ARCH_ARM) {
		append_matching(arm_flags);
	}
	else {
		append_matching(x86_flags);
	}

	return list;
}

ERL_NIF_TERM make_binary_from_fixed_buf(ErlNifEnv* env, const char* buf, size_t max_len)
{
	size_t len = strnlen(buf, max_len);
	ERL_NIF_TERM bin;
	unsigned char* ptr = enif_make_new_binary(env, len, &bin);
	if(len > 0) {
		std::memcpy(ptr, buf, len);
	}
	return bin;
}

ERL_NIF_TERM runtime_build_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	(void)argc;
	(void)argv;

	BLRuntimeBuildInfo info{};
	BLResult res = BLRuntime::query_build_info(&info);
	if(res != BL_SUCCESS) {
		return make_result_error(
		    env, "blendend_runtime_build_info"); // Or your existing error helper in nif_util.h
	}

	// Query system info briefly to know whether feature bits are x86 or ARM
	BLRuntimeSystemInfo sys_info{};
	BLRuntime::query_system_info(&sys_info);

	ERL_NIF_TERM map = enif_make_new_map(env);

	auto put = [&](const char* key, ERL_NIF_TERM val) {
		enif_make_map_put(env, map, enif_make_atom(env, key), val, &map);
	};

	std::string_view bt = build_type_to_str(info.build_type);

	put("major_version", enif_make_uint(env, info.major_version));
	put("minor_version", enif_make_uint(env, info.minor_version));
	put("patch_version", enif_make_uint(env, info.patch_version));
	put("build_type", enif_make_atom_len(env, bt.data(), bt.size()));
	put("baseline_cpu_features",
	    decode_cpu_features(env, info.baseline_cpu_features, sys_info.cpu_arch));
	put("supported_cpu_features",
	    decode_cpu_features(env, info.supported_cpu_features, sys_info.cpu_arch));
	put("max_image_size", enif_make_uint(env, info.max_image_size));
	put("max_thread_count", enif_make_uint(env, info.max_thread_count));
	put("compiler_info",
	    make_binary_from_fixed_buf(env, info.compiler_info, sizeof(info.compiler_info)));

	return enif_make_tuple2(env, enif_make_atom(env, "ok"), map);
}

ERL_NIF_TERM runtime_resource_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
  (void)argc;
  (void)argv;

  BLRuntimeResourceInfo info{};
  BLResult res = BLRuntime::query_resource_info(&info);
  if (res != BL_SUCCESS) {
    return make_result_error(env, bl_result_as_string(res));
  }

  ERL_NIF_TERM map = enif_make_new_map(env);

  auto put_u64 = [&](const char* key, size_t val) {
    enif_make_map_put(
      env,
      map,
      enif_make_atom(env, key),
      enif_make_uint64(env, static_cast<ErlNifUInt64>(val)),
      &map
    );
  };

  put_u64("vm_used", info.vm_used);
  put_u64("vm_reserved", info.vm_reserved);
  put_u64("vm_overhead", info.vm_overhead);
  put_u64("vm_block_count", info.vm_block_count);

  put_u64("zm_used", info.zm_used);
  put_u64("zm_reserved", info.zm_reserved);
  put_u64("zm_overhead", info.zm_overhead);
  put_u64("zm_block_count", info.zm_block_count);

  put_u64("dynamic_pipeline_count", info.dynamic_pipeline_count);

  return make_result_ok(env, map);
}

constexpr std::string_view cpu_arch_to_str(uint32_t arch) noexcept {
  switch (arch) {
    case BL_RUNTIME_CPU_ARCH_X86:  return "x86";
    case BL_RUNTIME_CPU_ARCH_ARM:  return "arm";
    case BL_RUNTIME_CPU_ARCH_MIPS: return "mips";
    default:                       return "unknown";
  }
}


ERL_NIF_TERM runtime_system_info(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
  (void)argc;
  (void)argv;

  BLRuntimeSystemInfo info{};
  BLResult res = BLRuntime::query_system_info(&info);
  if (res != BL_SUCCESS) {
    return make_result_error(env, bl_result_as_string(res));
  }

  ERL_NIF_TERM map = enif_make_new_map(env);

  auto put = [&](const char* key, ERL_NIF_TERM val) {
    enif_make_map_put(env, map, enif_make_atom(env, key), val, &map);
  };

  std::string_view arch = cpu_arch_to_str(info.cpu_arch);

  put("cpu_arch", enif_make_atom_len(env, arch.data(), arch.size()));
  put("cpu_features", decode_cpu_features(env, info.cpu_features, info.cpu_arch));
  put("core_count", enif_make_uint(env, info.core_count));
  put("thread_count", enif_make_uint(env, info.thread_count));
  put("thread_stack_size", enif_make_uint(env, info.thread_stack_size));
  put("allocation_granularity", enif_make_uint(env, info.allocation_granularity));
  put("cpu_vendor", make_binary_from_fixed_buf(env, info.cpu_vendor, sizeof(info.cpu_vendor)));
  put("cpu_brand", make_binary_from_fixed_buf(env, info.cpu_brand, sizeof(info.cpu_brand)));

  return make_result_ok(env, map);
}