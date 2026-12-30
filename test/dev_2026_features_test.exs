defmodule Blendend.Dev2026FeaturesTest do
  use ExUnit.Case, async: true

  alias Blendend.{Canvas, Path}
  alias Blendend.Canvas.{Fill, Stroke}
  alias Blendend.Style.Color
  alias Blendend.Image
  # Helper to read raw PRGB32 {r, g, b, a} pixel at {x, y} from a Canvas
  defp pixel_at(canvas, x, y) do
    canvas
    |> Image.from_canvas!()
    |> Image.pixel_at!(x, y)
  end

  describe "stroke dashing (dash_array and dash_offset)" do
    test "renders alternating opaque dashes and transparent gaps" do
      c = Canvas.new!(100, 20)
      Canvas.clear!(c)

      # 10px solid dash followed by 10px gap along y = 10
      Stroke.line!(c, 0, 10, 100, 10,
        stroke: Color.rgb!(255, 0, 0),
        stroke_width: 4.0,
        dash_array: [10, 10]
      )

      # Inside first dash [0..10) -> red
      assert {255, 0, 0, 255} = pixel_at(c, 5, 10)
      # Inside first gap [10..20) -> transparent
      assert {0, 0, 0, 0} = pixel_at(c, 15, 10)
      # Inside second dash [20..30) -> red
      assert {255, 0, 0, 255} = pixel_at(c, 25, 10)
    end

    test "shifts pattern when dash_offset is set" do
      c = Canvas.new!(100, 20)
      Canvas.clear!(c)

      # Offset by 10px shifts the first gap into [0..10) and first dash into [10..20)
      Stroke.line!(c, 0, 10, 100, 10,
        stroke: Color.rgb!(0, 255, 0),
        stroke_width: 4.0,
        dash_array: [10, 10, 10, 10, 10, 10],
        dash_offset: 10.0
      )

      assert {0, 0, 0, 0} = pixel_at(c, 5, 10)
      assert {0, 255, 0, 255} = pixel_at(c, 15, 10)
    end

    test "supports dynamic dash arrays longer than 4-element SSO boundary" do
      c = Canvas.new!(120, 20)
      Canvas.clear!(c)

      Stroke.line!(c, 0, 10, 120, 10,
        stroke: Color.rgb!(0, 0, 255),
        stroke_width: 4.0,
        dash_array: [10, 10, 10, 10, 10, 10]
      )

      assert {0, 0, 255, 255} = pixel_at(c, 5, 10)
      assert {0, 0, 0, 0} = pixel_at(c, 15, 10)
    end

    test "rejects invalid dash_array values" do
      c = Canvas.new!(40, 40)

      assert {:error, _} =
               Stroke.line(c, 0, 10, 40, 10,
                 stroke: Color.rgb!(255, 0, 0),
                 dash_array: [-5, 10]
               )

      assert {:error, _} =
               Stroke.line(c, 0, 10, 40, 10,
                 stroke: Color.rgb!(255, 0, 0),
                 dash_array: :not_a_list
               )
    end
  end

  describe "Path.fit_to/3 with BLPathFitFlags" do
    test "defaults to :contain (preserves aspect ratio and centers)" do
      # 20x10 wide rectangle (2:1 aspect ratio)
      p =
        Path.new!()
        |> Path.add_rect!(0, 0, 20, 10)
        |> Path.fit_to!({0, 0, 100, 100})

      # Scaled to 100x50 and vertically centered at y = 25..75
      assert Path.hit_test(p, 50, 50) == :in
      assert Path.hit_test(p, 50, 10) == :out
      assert Path.hit_test(p, 50, 90) == :out
    end

    test "supports :fill to stretch independently along both axes" do
      p =
        Path.new!()
        |> Path.add_rect!(0, 0, 20, 10)
        |> Path.fit_to!({0, 0, 100, 100}, :fill)

      assert Path.hit_test(p, 50, 10) == :in
      assert Path.hit_test(p, 50, 90) == :in
    end

    test "supports combining alignment and :shrink_only flags" do
      # Small 10x10 square inside a 100x100 box with [:contain, :align_x_min, :align_y_min, :shrink_only]
      p =
        Path.new!()
        |> Path.add_rect!(50, 50, 10, 10)
        |> Path.fit_to!({0, 0, 100, 100}, [:contain, :align_x_min, :align_y_min, :shrink_only])

      # Remains 10x10 pinned to top-left {0, 0}..{10, 10}
      assert Path.hit_test(p, 5, 5) == :in
      assert Path.hit_test(p, 15, 15) == :out
    end

    test "returns error on unknown fit flag" do
      p = Path.new!() |> Path.add_rect!(0, 0, 10, 10)
      assert {:error, _} = Path.fit_to(p, {0, 0, 50, 50}, :invalid_flag)
    end
  end

  describe "Path.conic_to/6" do
    test "rasterizes a rational quadratic curve" do
      c = Canvas.new!(100, 100)
      Canvas.clear!(c)

      p =
        Path.new!()
        |> Path.move_to!(10, 80)
        |> Path.conic_to!(50, 10, 90, 80, 0.70710678)
        |> Path.close!()

      Fill.path!(c, p, fill: Color.rgb!(255, 0, 0))

      # Interior of the arch should be filled red
      assert {255, 0, 0, 255} = pixel_at(c, 50, 60)
      # Outside above the control apex should remain transparent
      assert {0, 0, 0, 0} = pixel_at(c, 50, 15)
    end
  end

  describe "Path.join_path/2" do
    test "joins open contour without inserting an extra MoveTo vertex" do
      seg1 =
        Path.new!()
        |> Path.move_to!(10, 10)
        |> Path.line_to!(60, 10)

      seg2 =
        Path.new!()
        |> Path.move_to!(60, 10)
        |> Path.line_to!(60, 60)

      # seg1 has 2 vertices; join_path drops seg2's initial MoveTo (adds only 1 vertex)
      Path.join_path!(seg1, seg2)
      assert Path.vertex_count!(seg1) == 3

      # Closing the joined path forms a single triangle
      Path.close!(seg1)
      assert Path.hit_test(seg1, 50, 20) == :in
      assert Path.hit_test(seg1, 20, 50) == :out
    end
  end
end
