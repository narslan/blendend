#pragma once
#include <blend2d/blend2d.h>
#include <cstdint>
#include <erl_nif.h>
#include <memory>
#include <new>

template <typename T>
struct NifResource {
	// Resource type is shared per T, initialized when open/2 is called.
	static inline ErlNifResourceType* type = nullptr;

	// Recover the original `enif_alloc_resource` pointer stored right before `T*`
	static void* raw_from_ptr(T* res)
	{
		return *(reinterpret_cast<void**>(res) - 1);
	}

	// Align `raw` to `alignof(T)` while leaving room for a `void*` back-pointer
	static T* ptr_from_raw(void* raw)
	{
		constexpr size_t kAlign = alignof(T) < alignof(void*) ? alignof(void*) : alignof(T);
		void* p = static_cast<char*>(raw) + sizeof(void*);
		size_t space = sizeof(T) + kAlign;
		void* aligned = std::align(kAlign, sizeof(T), p, space);
		return static_cast<T*>(aligned);
	}

	static void dtor([[maybe_unused]] ErlNifEnv* env, void* obj)
	{
		T* res = ptr_from_raw(obj);
		if(res) {
			res->destroy();
			res->~T();
		}
	}

	static int open(ErlNifEnv* env, const char* module_name, const char* name)
	{
		ErlNifResourceFlags flags =
		    static_cast<ErlNifResourceFlags>(ERL_NIF_RT_CREATE | ERL_NIF_RT_TAKEOVER);

		type = enif_open_resource_type(env, module_name, name, &dtor, flags, nullptr);

		return type ? 0 : -1;
	}

	static T* get(ErlNifEnv* env, ERL_NIF_TERM term)
	{
		void* raw = nullptr;
		if(!enif_get_resource(env, term, type, &raw) || !raw)
			return nullptr;
		return ptr_from_raw(raw);
	}

	static T* alloc()
	{
		if(!type)
			return nullptr;

		constexpr size_t kAlign = alignof(T) < alignof(void*) ? alignof(void*) : alignof(T);
		void* raw = enif_alloc_resource(type, sizeof(T) + kAlign + sizeof(void*));
		if(!raw)
			return nullptr;

		T* res = ptr_from_raw(raw);
		*(reinterpret_cast<void**>(res) - 1) = raw;
		new(res) T();
		return res;
	}

	// Box the resource into a term & hand ownership to BEAM.
	static ERL_NIF_TERM make(ErlNifEnv* env, T* res)
	{
		void* raw = raw_from_ptr(res);
		ERL_NIF_TERM term = enif_make_resource(env, raw);
		enif_release_resource(raw);
		return term;
	}

	static void keep(T* res)
	{
		if(res)
			enif_keep_resource(raw_from_ptr(res));
	}

	static void release(T* res)
	{
		if(res)
			enif_release_resource(raw_from_ptr(res));
	}
};
