# Repository Guidelines

- Elixir source in `lib/` (canvas, path, text, style modules); tests in `test/` with helpers in `test/support/`.
- Native NIF C++20 code lives in `c_src/`; builds to `priv/blendend.so`.
- Assets/fonts in `priv/`; `_build/` and `deps/` are generated; `Makefile` drives the native build via `elixir_make`.
- I want to also learn idiomatic ways of C++20.

## Build, Test, and Development Commands

- `mix deps.get` — install Elixir deps.
- `mix compile` — build Elixir + NIF (needs Blend2D and a C++ toolchain).
- `make` (optional) — manual native build; add `DEBUG=1` for symbols.
- `mix test` or `MIX_ENV=test mix test --trace` — run ExUnit.
- `mix format` / `mix format --check-formatted` — apply or verify formatting.

## Coding Style & Naming Conventions

- Use the default formatter; 2-space indent and pipeline-friendly layout.
- Modules are CamelCase; functions/vars snake_case; tests named `*_test.exs`.
- Keep NIF wrappers thin and return updated structs for piping.
- C++ builds with `-std=c++20 -Wall -Wextra -fPIC`; keep files scoped to a domain.
- Use the snake_case convention of latest `blend2d`

## Testing Guidelines

- ExUnit only; `test/support/` is already on the test path.
- Use descriptive strings in `describe` blocks; add regressions for NIF safety (see `test/nif_*_test.exs`).
- Write any rendered outputs to `test/tmp/` and avoid committing artifacts.

## fèngmò (凤墨 / 鳳墨)

- Lives at `../fengmo` with `{:blendend, path: "../fengmo"}`; it runs against your local checkout.
- `fèngmò (凤墨 / 鳳墨)` is a zero-latency Mandarin dictionary built with Elixir, Phoenix, and [blendend](https://github.com/narslan/blendend) (Blend2D).

- We use it to experiment with new features of blendend and other blendend projects.

## Commit & Pull Request Guidelines

- Commit subjects: short, imperative (e.g., `add canvas clipping check`); one logical change per commit.
- PRs should state intent, native/build impacts (Blend2D, toolchain), and command output (`mix test`, `mix format --check-formatted`); include renders only when they clarify a visual change.

## Native Dependencies & Environment

- Blend2D must be installed and linkable (`-lblend2d`); headers available to `g++`.
- Keep flags/paths in `Makefile` so `elixir_make` stays reproducible.
- If `blendend.so` fails to load, ensure `priv/` has a fresh build and your system can locate Blend2D libs.

### Current c_src file layout

▶ tree c_src
c_src
├── canvas
│ ├── canvas.cpp
│ ├── canvas.h
│ └── effects.cpp
├── geometries
│ ├── matrix2d.cpp
│ ├── matrix2d.h
│ ├── path.cpp
│ ├── path.cpp
│ ├── path_on_path.cpp
│ ├── path_on_path.h
│ └── path.h
├── images
│ ├── blur.cpp
│ ├── blur.h
│ ├── image.cpp
│ └── image.h
├── nif
│ ├── blendend_nif_entry.cpp
│ ├── nif_resource.h
│ ├── nif_templates.h
│ └── nif_util.h
├── styles
│ ├── color.cpp
│ ├── gradient.cpp
│ ├── pattern.cpp
│ └── styles.h
└── text
├── face.cpp
├── font.cpp
├── font.h
├── glyph_buffer.cpp
├── glyph_buffer.h
├── glyph_run.cpp
└── glyph_run.h
