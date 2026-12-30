defmodule Blendend.Text.GlyphBuffer do
  @moduledoc """
  A glyph buffer holds UTF-8 input text and, after shaping, the glyph
  IDs, clusters, and positions produced by a font.

  We normally don't draw directly from a `GlyphBuffer`; we turn it into a
  `GlyphRun` first.
  """

  @opaque t :: reference()

  alias Blendend.Native
  alias Blendend.Error

  @doc """
  Allocates a glyph buffer initialized with the given UTF-8 `text`.

  On success, returns `{:ok, gb}`, where `gb` is an opaque glyph-buffer
  resource.

  On failure, returns `{:error, reason}`.
  """
  @spec new(String.t()) :: {:ok, t()} | {:error, term()}
  def new(text) when is_binary(text) do
    Native.glyph_buffer_new(text)
  end

  @doc """
  Same as `new/1`, but returns the glyph buffer directly.

  On success, returns the buffer.

  On failure, raises `Blendend.Error`.

  ## Examples

      gb =
        GlyphBuffer.new!("Hello")
        |> Font.shape!(font)
  """
  @spec new!(String.t()) :: t()
  def new!(text) do
    case new(text) do
      {:ok, gb} -> gb
      {:error, reason} -> raise Error.new(:glyph_buffer_new, reason)
    end
  end
end
