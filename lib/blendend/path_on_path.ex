defmodule Blendend.PathOnPath do
  @moduledoc """
  Lays source `Blendend.Path` geometry onto a target spine `Blendend.Path` using
  Blend2D's `BLPathOnPath`.

  Commonly used to bend text outlines, decorative strokes, or vector motifs along
  curved paths.

  ## Coordinate Mapping (`{x, y}` → `{s, n}`)

  Before mapping onto the spine, `src` is shifted by `origin` (`{ox, oy}`),
  giving shifted coordinates `{x', y'} = {x + ox, y + oy}`:

  1. Before mapping, `src` is translated by `origin` (`{x, y}`).
  2. Each resulting **X** coordinate is measured as distance along the spine by
     **arc length**.
  3. Each resulting **Y** coordinate becomes a perpendicular offset along the
     spine's **left normal** (in Blend2D's Y-down canvas, negative Y shifts
     above/outside a left-to-right spine, and positive Y shifts below/inside).

  ## Corner, Endpoint

  * **Corners**: By default, sharp vertices along the spine are joined by
    circular arcs centered at the vertex. Pass `flags: [:flat_corners]` to join
    non-smooth corners with straight bevel lines instead.
  * **Endpoints**: By default, the spine extends infinitely along its start and
    end tangents. Pass `flags: [:clip_source]` to cut the source path at the
    start and end of the spine's arc length.

  ## Example: Bending Text Outlines Along a Curve

      {:ok, spine} = Blendend.Path.new()
      :ok = Blendend.Path.move_to(spine, 40.0, 200.0)
      :ok = Blendend.Path.cubic_to(spine, 160.0, 60.0, 320.0, 60.0, 440.0, 200.0)

      # Precompute spine spans
      {:ok, pop} = Blendend.PathOnPath.new(spine)

      # Warp `text_outlines` starting 12px along the spine and 4px above it
      {:ok, warped} = Blendend.Path.new()
      {:ok, warped} =
        Blendend.PathOnPath.apply(warped, pop, text_outlines,
          origin: {12.0, 4.0},
          flags: [:clip_source]
        )
  """

  alias Blendend.{Native, Path}

  @type t :: reference()
  @type flag :: :flat_corners | :clip_source
  @type create_opt :: {:tolerance, number()} | {:offset_parameter, number()}

  @doc "Creates an empty `PathOnPath` layout with no spine."
  @spec new() :: {:ok, t()} | {:error, term()}
  def new do
    Native.path_on_path_new()
  end

  @doc """
  Creates a `PathOnPath` layout, retains `spine`, and precomputes its quadratic
  spans for repeated `apply/4` calls.

  ## Options

    * `:tolerance` (or `:simplify_tolerance`) - Positive finite tolerance
      controlling local curve simplification and fitting.
    * `:offset_parameter` - Positive finite parameter controlling offset curve
      approximation.
  """
  @spec new(Path.t(), [create_opt()]) :: {:ok, t()} | {:error, term()}
  def new(spine, opts \\ []) do
    with {:ok, pop} <- new(),
         :ok <- Native.path_on_path_create(pop, spine, opts) do
      {:ok, pop}
    end
  end

  @spec new!(Path.t(), [create_opt()]) :: t()
  def new!(spine, opts \\ []) do
    case new(spine, opts) do
      {:ok, pop} -> pop
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end

  @doc """
  Replaces the spine on an existing `PathOnPath` layout and prepares its spans.
  On failure, `pop` retains its previous spine and options.
  """
  @spec create(t(), Path.t(), [create_opt()]) :: {:ok, t()} | {:error, term()}
  def create(pop, spine, opts \\ []) do
    with :ok <- Native.path_on_path_create(pop, spine, opts) do
      {:ok, pop}
    end
  end

  @doc "Clears the retained spine and resets `pop` to an empty state."
  @spec reset(t()) :: {:ok, t()} | {:error, term()}
  def reset(pop) do
    with :ok <- Native.path_on_path_reset(pop) do
      {:ok, pop}
    end
  end

  @doc "Returns `true` if `pop` has no spine."
  @spec empty?(t()) :: boolean()
  def empty?(pop) do
    case Native.path_on_path_empty(pop) do
      bool when is_boolean(bool) -> bool
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end

  @doc "Returns a copy of the spine `Blendend.Path` retained by `pop`."
  @spec spine(t()) :: {:ok, Path.t()} | {:error, term()}
  def spine(pop) do
    Native.path_on_path_spine(pop)
  end

  @doc """
  Translates `src` by `:origin` in spine coordinates, maps it onto `pop`'s spine,
  and appends the resulting geometry to `dst`. `dst` and `src` may be the same path.

  ## Options

    * `:origin` - `{x, y}` offset applied to `src` before mapping (default `{0.0, 0.0}`).
      `x` shifts the starting distance along the spine; `y` shifts perpendicular
      to the spine along its left normal.
    * `:flags` - List of layout flags (default `[]`):
      * `:flat_corners` - Join sharp spine corners with straight lines instead of circular arcs.
      * `:clip_source` - Clip `src` at the start and end of the spine instead of extending along end tangents.
  """
  @spec apply(Path.t(), t(), Path.t(), keyword()) :: {:ok, Path.t()} | {:error, term()}
  def apply(dst, pop, src, opts \\ []) do
    origin = Keyword.get(opts, :origin, {0.0, 0.0})
    flags = Keyword.get(opts, :flags, [])

    with :ok <- Native.path_on_path_apply(pop, dst, src, origin, flags) do
      {:ok, dst}
    end
  end

  @spec apply!(Path.t(), t(), Path.t(), keyword()) :: Path.t()
  def apply!(dst, pop, src, opts \\ []) do
    case __MODULE__.apply(dst, pop, src, opts) do
      {:ok, path} -> path
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end
end
