# blendend

`blendend` brings [Blend2D](https://github.com/blend2d/blend2d)'s fast, high-quality 2D vector renderer to Elixir.
It gives you crisp antialiased shapes, gradients, text, and blending through an Elixir API that calls Blend2D directly via NIFs.

<p align="center">
  <img src="docs/images/logo.png" alt="blendend logo" width="200">
</p>

## Features

- Canvas API: fill/stroke shapes, work with paths, transforms, and compositing.
- Text handling and layout: load fonts, measure text, and draw crisp glyphs.
- Gradients, patterns, blur effects, and masks.
- Expressive drawing DSL and macros for comfortable sketching.
- Headless rendering for charts/reports (matplotlib AGG–style) and generative art (p5.js–style).
- Built for speed via Blend2D.

## Installation

Add blendend to your mix.exs dependencies:

```elixir
def deps do
  [
    {:blendend, "~> 0.4"}
  ]
end
```

Then fetch and compile:

```sh
mix deps.get
```

### Precompiled Binaries & Building from Source

`blendend` statically links `Blend2D` and `AsmJit`, so no system  
libraries are required. Precompiled NIF archives are downloaded automatically for:

- x86_64-linux-gnu
- aarch64-linux-gnu
- x86_64-apple-darwin
- aarch64-apple-darwin

To build from source instead (or on another target),
set BLENDEND_BUILD=1 before compiling.
Source builds require cmake, git, and a C++17 compiler:

```sh
BLENDEND_BUILD=1 mix deps.compile blendend
```

### Quick start

#### Interactive Tour (Livebook)

To explore blendend interactively, open notebooks/blendend_intro.livemd in Livebook. It walks through canvases, shapes, paths, gradients and matrix transforms with inline PNG previews.
For a larger collection of runnable sketches, animations, and generative art ports, see [blendend_playground_phx](https://github.com/narslan/blendend_playground_phx).

#### Examples

blendend provides both a declarative drawing DSL (Blendend.Draw, recommended) and
lower-level modules (Blendend.Canvas, Blendend.Path, Blendend.Text) for fine-grained control.

```elixir
use Blendend.Draw

draw 300, 200, "priv/hello_blendend.png" do
  bg =
    linear_gradient 0, 0, 300, 200 do
      add_stop(0.0, rgb(25, 35, 60))
      add_stop(1.0, rgb(65, 115, 175))
    end

  clear(fill: bg)
  circle(150, 100, 65, fill: rgb(255, 210, 80, 220))
  line(40, 175, 260, 175, stroke: rgb(255, 255, 255), stroke_width: 3.0)
end

```

### Rendering UTF-8 Text (using low-level API)

```elixir
alias Blendend.Canvas
alias Blendend.Canvas.Fill
alias Blendend.Text.{Face, Font}

face = Face.load!("priv/fonts/Alegreya-Regular.otf")
font = Font.create!(face, 36.0)

canvas = Canvas.new!(400, 120)
text_color = Blendend.Style.Color.rgb!(30, 30, 30)
bg_color = Blendend.Style.Color.rgb!(245, 245, 245)
Fill.clear!(canvas, fill: bg_color)
Fill.utf8_text!(canvas, font, 32.0, 72.0, "Hello, blendend!", fill: text_color )
Canvas.save!(canvas, "priv/hello_text.png")
```

## DSL Overview

In blendend, colors, gradients, paths, shadows, and transforms are expressed directly inside Blendend.Draw blocks, keeping styling local to each shape.

#### Colors

```elixir
rgb(255, 255, 0)        # opaque yellow
rgb(255, 255, 0, 150)   # translucent yellow
hsv(0, 1.0, 1.0)        # opaque red
hsv(0, 1.0, 1.0, 0)     # fully transparent
```

#### Gradient

```elixir
grad =
  linear_gradient 0, 0, 0, 200 do
    add_stop(0.0, rgb(255, 0, 0))
    add_stop(0.5, rgb(0, 255, 0))
    add_stop(1.0, rgb(0, 0, 255))
  end

box(0, 0, 100, 200, fill: grad)
```

#### Transformation

```elixir
# Build a transform matrix
m =
  matrix do
    translate(100, 100)
    rotate(:math.pi() / 4)
  end

# Construct a reusable path
p1 =
  path do
    move_to 0.0, 0.0
    line_to 100.0, 100.0
  end

# Stroke with transform applied
with_transform m do
  stroke_path p1, stroke: rgb(0, 0, 0), stroke_width: 5.0
end

# Render a soft drop shadow
shadow_path(p1, 10.0, 8.0, 15.0, fill: rgb(250, 0, 0, 150))

```

#### Text Shaping & Glyph Runs

For fine-grained typography, metrics, or glyph outlines, use the Blendend.Text pipeline directly:

```elixir
alias Blendend.Text.{Face, Font, GlyphBuffer, GlyphRun}

canvas = Blendend.Canvas.new!(400, 120)
face = Face.load!("priv/fonts/Alegreya-Regular.otf")
font = Font.create!(face, 42.0)
color = Blendend.Style.Color.rgb(60,60, 60)
gb = GlyphBuffer.new!("elixir")
:ok = Font.shape!(font, gb)
run = GlyphRun.new!(gb)
GlyphRun.fill!(canvas, font, 60.0, 140.0, run, fill: color)
```

#### Alpha Values in `Blendend.Draw`

- **Color constructors (`rgb/3`, `rgb/4`):** Expect `0..255` integer channels.
- **Opacity options & macros (`alpha:`, `stroke_alpha:`, `with_alpha/2`, `blit_image` `alpha:`):**
  Expect normalized floats in `0.0..1.0`. Both `with_alpha/2` and `blit_image`'s `:alpha`

## Gallery

<table>
  <tr>
    <td width="50%">
      <strong>Vector tracing</strong><br>
      <img src="docs/images/tiger.png" alt="Vector tiger head with dynamic strokes" title="Vector tiger head rendered with blendend" />
    </td>
    <td width="50%">
      <strong>Blur effect</strong><br>
      <img src="docs/images/floral_waves.png" alt="Layered flower waves with blur" title="Flower waves rendered with blendend" />
    </td>
  </tr>
  <tr>
    <td width="50%">
      <strong>Color blending</strong><br>
      <img src="docs/images/burn_grid.png" alt="Grid of gradients with burn blend" title="p5.js burn grid port rendered with blendend" />
    </td>  
    <td width="50%">
      <strong>Path flattening</strong><br>
      <img src="docs/images/iex.png" alt="iex with noisy outlines" title="Path flattening on the letters of iEx" />
    </td>
  </tr>
  <tr>
      <td width="50%">
      <strong>Glyph Bounds</strong><br>
      <img src="docs/images/glyph_bounds.png" alt="Glyph bounds" title="Glyph bounds" />
    </td>
    <td width="50%">
    </td>
  </tr>
</table>

## Licenses

- This project is released under the MIT License (see `LICENSE`).
- `blend2d` is licensed under the zlib license.
- `priv/fonts/Alegreya-Regular.otf` is distributed under the SIL Open Font License.
- The burn grid demo and flower waves (which are available in `blendend_playground`) are adapted from takawo's original p5.js sketch (https://openprocessing.org/user/6533) and shared under the Creative Commons BY-NC-SA 3.0 license (https://creativecommons.org/licenses/by-nc-sa/3.0/).
