defmodule Blendend.PathOnPath do
  @moduledoc """
  Wraps Blend2D's `BLPathOnPath` 2D vector path-warping engine.

  Prepares a spine `Blendend.Path` once and maps source `Blendend.Path` geometry
  (such as glyph outlines or decorative motifs) along the spine's arc length and
  left normal.
  """

  alias Blendend.{Native, Path}

  @type t :: reference()
  @type flag :: :flat_corners | :clip_source
  @type create_opt :: {:tolerance, number()} | {:offset_parameter, number()}

  @doc "Creates an empty `PathOnPath` resource."
  @spec new() :: {:ok, t()} | {:error, term()}
  def new do
    Native.path_on_path_new()
  end

  @doc """
  Creates and prepares a `PathOnPath` layout from `spine`.

  ## Options
    * `:tolerance` - Positive finite simplification tolerance for curve flattening.
    * `:offset_parameter` - Positive finite offset parameter.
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

  @doc "Re-prepares an existing `PathOnPath` with a new `spine`."
  @spec create(t(), Path.t(), [create_opt()]) :: {:ok, t()} | {:error, term()}
  def create(pop, spine, opts \\ []) do
    with :ok <- Native.path_on_path_create(pop, spine, opts) do
      {:ok, pop}
    end
  end

  @doc "Resets `pop` to an empty state."
  @spec reset(t()) :: {:ok, t()} | {:error, term()}
  def reset(pop) do
    with :ok <- Native.path_on_path_reset(pop) do
      {:ok, pop}
    end
  end

  @doc "Returns `true` if `pop` has no prepared spine."
  @spec empty?(t()) :: boolean()
  def empty?(pop) do
    case Native.path_on_path_empty(pop) do
      bool when is_boolean(bool) -> bool
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end

  @doc "Returns a copy of the retained spine `Blendend.Path`."
  @spec spine(t()) :: {:ok, Path.t()} | {:error, term()}
  def spine(pop) do
    Native.path_on_path_spine(pop)
  end

  @doc """
  Warps `src` onto `pop`'s prepared spine and appends the resulting geometry to `dst`.
  `dst` and `src` may be the same path.

  ## Options
    * `:origin` - `{x, y}` tuple translating `src` in spine coordinates (default `{0.0, 0.0}`).
    * `:flags` - List of `:flat_corners` and/or `:clip_source` (default `[]`).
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
