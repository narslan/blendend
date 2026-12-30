#pragma once
#include <blend2d/blend2d.h>
#include <cstdint>
#include <erl_nif.h>
#include <new>

template <typename T>
struct NifResource {
  static inline ErlNifResourceType* type = nullptr;

  struct alignas(T) AlignedStorage {
    void* raw;
    alignas(T) unsigned char storage[sizeof(T)];
  };

  static AlignedStorage* slot_from_raw(void* raw) noexcept
  {
    constexpr uintptr_t kAlign = alignof(AlignedStorage);
    uintptr_t addr = reinterpret_cast<uintptr_t>(raw);
    uintptr_t aligned = (addr + kAlign - 1) & ~(kAlign - 1);
    return reinterpret_cast<AlignedStorage*>(aligned);
  }

  static void* raw_from_ptr(T* res) noexcept
  {
    auto* base = reinterpret_cast<unsigned char*>(res) - offsetof(AlignedStorage, storage);
    return reinterpret_cast<AlignedStorage*>(base)->raw;
  }

  static void dtor([[maybe_unused]] ErlNifEnv* env, void* obj)
  {
    auto* slot = slot_from_raw(obj);
    T* res = std::launder(reinterpret_cast<T*>(slot->storage));
    res->destroy();
    res->~T();
  }

  static int open(ErlNifEnv* env, const char* module_name, const char* name)
  {
    auto flags = static_cast<ErlNifResourceFlags>(ERL_NIF_RT_CREATE | ERL_NIF_RT_TAKEOVER);
    type = enif_open_resource_type(env, module_name, name, &dtor, flags, nullptr);
    return type ? 0 : -1;
  }

  static T* get(ErlNifEnv* env, ERL_NIF_TERM term)
  {
    void* obj = nullptr;
    if(!enif_get_resource(env, term, type, &obj) || !obj)
      return nullptr;
    return std::launder(reinterpret_cast<T*>(slot_from_raw(obj)->storage));
  }

  static T* alloc()
  {
    if(!type)
      return nullptr;

    void* raw = enif_alloc_resource(type, sizeof(AlignedStorage) + alignof(AlignedStorage));
    if(!raw)
      return nullptr;

    auto* slot = slot_from_raw(raw);
    slot->raw = raw;
    return new(slot->storage) T();
  }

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
