## [0.5.5]

### Added

- **2D Vector Path-on-Path Warping (`Blendend.PathOnPath`)**: Added C++20 NIF bindings (`c_src/geometries/path_on_path.cpp`) and Elixir module `Blendend.PathOnPath` wrapping Blend2D's `BLPathOnPath` engine (`new/0`, `new/2`, `new!/2`, `create/3`, `reset/1`, `empty?/1`, `spine/1`, `apply/4`, and `apply!/4`) with support for `:tolerance`, `:offset_parameter`, `:origin`, and `:flat_corners` / `:clip_source` flags.
- **ExUnit Coverage**: Added `test/path_on_path_test.exs` verifying spine preparation, path warping, inspection, and reset behavior.
- **Documentation & ExUnit Coverage**: Documented curvilinear `(s, n)` arc-length/left-normal coordinate mapping, corner/endpoint rules, and added `test/path_on_path_test.exs`.

## [0.5.4]

### Added

- **`Blendend.Runtime` & `BLRuntime::query_build_info` NIF**: Added native C++20 bindings (`c_src/runtime/runtime.cpp`) and Elixir wrapper `Blendend.Runtime.build_info/0` (`%Blendend.Runtime.BuildInfo{}`) exposing Blend2D version numbers, build type (`:debug` | `:release`), baseline/supported SIMD CPU feature flags, max image size, max thread count, and compiler info.
- **Render Telemetry Helper (`Blendend.Runtime.measure/2`)**: Added `Blendend.Runtime.measure/2` and `%Blendend.Runtime.Measurement{}` to capture monotonic execution duration (`duration_us`, `duration_ms/1`), wall-clock timestamp, before/after `ResourceInfo` snapshots, and signed memory/JIT pipeline deltas, along with `to_tsdb_point/2` for time-series ingestion.
- **Blend2D Resource & Memory Telemetry (`Blendend.Runtime.resource_info/0`)**: Added C++20 NIF bindings (`BLRuntime::query_resource_info`) and `%Blendend.Runtime.ResourceInfo{}` struct exposing virtual/zeroed memory usage (`vm_used`, `vm_reserved`, `vm_overhead`, `vm_block_count`, `zm_used`, `zm_reserved`, `zm_overhead`, `zm_block_count`) and JIT `dynamic_pipeline_count`, along with `to_metrics_map/1` for time-series ingestion.

- **Host System Telemetry (`Blendend.Runtime.system_info/0`)**: Added C++20 NIF bindings (`BLRuntime::query_system_info`) and `%Blendend.Runtime.SystemInfo{}` struct exposing host CPU architecture, detected SIMD features, core/thread counts, stack size, allocation granularity, and CPU vendor/brand strings.
- **ExUnit Coverage**: Extended `test/runtime_test.exs` to verify resource counters and host system metadata.
- **ExUnit Coverage**: Added tests in `test/runtime_test.exs` verifying `measure/2` delta calculations and TSDB point formatting.
- **ExUnit Coverage**: Added `test/runtime_test.exs` verifying runtime build info querying .

## [0.5.3]

### Changed

- Readme: C++20 is the compiler requirement for building is now.
- Makefile: Pull the main branch of Blend2D instead of dev.

## [0.5.2]

### Fixed

- Fixed a double-free crash in Blendend.Text.Face.has_glyph?/2 (face_has_glyph) by caching the BLCoverageSet once per FontFace resource via std::call_once instead of destroying temporary get_cmap_coverage results on every lookup.

## [0.5.1]

### Fixed

- Updated Blendend.Path.vertex_at/2 and Blendend.Path.debug_dump/1 to iterate via BLPathIterator so vertex commands and conic weights are decoded from Blend2D's reverse-control path buffer.

### Removed

- Removed Blendend.Path.flatten/2 and flatten!/2.
- Removed unused Blendend.Path.segments/1 and Blendend.Path.sample/3 helpers.

## [0.5.0]

### Added

- Stroke dashing support via :dash_array and :dash_offset options across all stroke drawing functions.
- Blendend.Path.join_path/2 and join_path!/2 to append contours onto an open path.
- Blendend.Path.fit_to/3 and fit_to!/3 with BLPathFitFlags.
- Native rational quadratic curve rendering in Blendend.Path.conic_to/6 and conic_to!/6r.
- Strict style option validation in shape, text, and glyph NIF templates (returning {:error, ...} when style options such as :dash_array are malformed).

### Changed

- Updated C++ NIF bindings and NifResource<T> aligned storage to support Blend2D's new 32-byte BLObject ABI (BLStrokeOptions, BLGlyphBuffer, BLCoverageSet, and BLPath).
- Updated FontFace glyph coverage lookups for Font..
- Updated Path.vertex_count/1 expectations for closed paths.

### Fixed

- Corrected Blendend.Text.Layout.measure/2 and passing arguments to Font.shape!/2 in correct order.

## [0.4.5]

### Added

- Optional `:comp_op` and `:alpha` keyword options to `Blendend.Canvas.blit_image/5`, `blit_image!/5`, `blit_image/7`, and `blit_image!/7` with automatic `save_state`/`restore_state` scoping.

### Changed

- Unified `Blendend.Canvas.blit_image` and `blit_image!` clauses using default `opts \\ []` while keeping zero-overhead fast paths for `/4` and `/6` calls.
- Simplified `Blendend.Draw.blit_image/4` and `blit_image/6` to delegate option handling directly to `Blendend.Canvas.blit_image!`.

## [0.4.4]

### Added

- `Blendend.Image.from_canvas/1` and `from_canvas!/1` to capture an independent image snapshot from a `Blendend.Canvas`.
- `Blendend.Draw.with_comp_op/2` macro to temporarily scope a compositing operator (`:src_over`, `:multiply`, `:modulate`, etc.) to a drawing block.
- `Blendend.Draw.with_alpha/2` macro to temporarily scale global alpha multiplicatively within a drawing block.
- `Blendend.Draw.blit_image/4` and `blit_image/6` with scoped `:comp_op` and `:alpha` options.

### Internal

- Centralized `BLCompOp` atom parsing via `parse_comp_op` in `styles.h`.
- Added NIF bindings for `BLContext::set_comp_op/1`, `BLContext::set_global_alpha/1`, and `BLContext::global_alpha/0`.

[0.4.3]

### Added

- Blendend.Image.from_data!/1 to decode an in-memory image binary directly and raise Blendend.Error on failure.

[0.4.2]

### Added

- Blendend.Style.Color.alpha/1 and Blendend.Style.Color.alpha!/1 to read the alpha channel (0..255) of a color resource.
- Blendend.Style.Color.set_alpha/2 and Blendend.Style.Color.alpha/2 (backed by the color_set_alpha/2 NIF) to derive a new color resource with an updated alpha value while preserving RGB channels.
- Blendend.Draw.alpha/1 and Blendend.Draw.alpha/2 DSL helpers for adjusting color alpha directly inside draw blocks.

### Fixed

- Corrected the @spec return type on Blendend.Style.Color.random/0 to t().
