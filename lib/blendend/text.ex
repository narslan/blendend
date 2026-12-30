defmodule Blendend.Text do
  @moduledoc """
  High-level text helpers for Blendend.

  This module is a surface over the lower-level text modules:

    * `Blendend.Text.Face`        – load and inspect font faces
    * `Blendend.Text.Font`        – create fonts, metrics, shaping
    * `Blendend.Text.GlyphBuffer` – input text / shaped glyph storage
    * `Blendend.Text.GlyphRun`    – view for shaped glyphs, ready to draw

  For the most direct "just draw this UTF-8 text" call, see
  `Blendend.Canvas.Fill.utf8_text/6` and `Blendend.Canvas.Stroke.utf8_text/6`.
  """

  alias Blendend.Error
  alias Blendend.Text.{Face, Font, GlyphBuffer, GlyphRun}

  @type face :: Face.t()
  @type font :: Font.t()
  @type glyph_run :: GlyphRun.t()

  @doc """
  Shapes `text` with the given `font` and returns `{:ok, glyph_run}`.

  Internally this:

    * allocates a `GlyphBuffer` initialized with `text`
    * shapes the buffer via `Font.shape/2`
    * wraps the result in a `GlyphRun`

  Use this when you want to inspect or reuse the shaped glyphs.

  On success, returns `{:ok, gr}`.

  On failure, returns `{:error, reason}`.
  """
  @spec shape(font(), String.t()) :: {:ok, glyph_run()} | {:error, term()}
  def shape(font, text) do
    with {:ok, gb} <- GlyphBuffer.new(text),
         :ok <- Font.shape(font, gb) do
      GlyphRun.new(gb)
    end
  end

  @doc """
  Same as `shape/2`, but returns the `GlyphRun` directly.

  On success, returns `gr`.

  On failure, raises `Blendend.Error`.

  ## Examples

      gr = Blendend.Text.shape!(font, "blendend!")
      Blendend.Text.GlyphRun.fill!(canvas, font, 60, 245, gr, fill: rgb(60, 60, 60))
  """
  @spec shape!(font(), String.t()) :: glyph_run()
  def shape!(font, text) do
    case shape(font, text) do
      {:ok, gr} -> gr
      {:error, reason} -> raise Error.new(:text_shape, reason)
    end
  end

  @doc """
  Computes text metrics for the given `text` and `font`.

  Internally this uses a glyph buffer and `Font.get_text_metrics/2`.

  On success, returns `{:ok, metrics}`.

  On failure, returns `{:error, reason}`.

  ## Examples

      iex> Blendend.Text.metrics(font, "blendend")
      {:ok,
       %{
         "advance_x" => 183.264,
         "advance_y" => -0.0,
         "bbox_x0" => 1.104,
         "bbox_x1" => 183.264,
         "bbox_y0" => -0.0,
         "bbox_y1" => -0.0
       }}
  """
  @spec metrics(font(), String.t()) :: {:ok, map()} | {:error, term()}
  def metrics(font, text) do
    case GlyphBuffer.new(text) do
      {:ok, gb} -> Font.text_metrics(font, gb)
      error -> error
    end
  end

  @doc """
  Same as `metrics/2`, but returns the metrics map directly.

  On success, returns `metrics`.

  On failure, raises `Blendend.Error`.
  """
  @spec metrics!(font(), String.t()) :: map()
  def metrics!(font, text) do
    case metrics(font, text) do
      {:ok, metrics} -> metrics
      {:error, reason} -> raise Error.new(:text_metrics, reason)
    end
  end
end
