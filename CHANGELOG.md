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
